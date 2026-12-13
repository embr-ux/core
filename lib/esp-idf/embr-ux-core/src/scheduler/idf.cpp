#include <embr/ux/scheduler/idf.h>

namespace embr::ux::scheduler::idf {

context::time_point context::spin_target() const
{
    // From here the return means "spin until", not what's armed.  With no
    // prewake the alarm fires right on the target, so there's never a
    // remainder.  The window test below can't pass then either, this just
    // skips the clock read
    if(prewake_us == 0) return none;

    const time_point now = clock_type::now();

    // At or past the target, or armed_ is stale since a fired alarm doesn't
    // clear it: nothing to spin.  Disarmed lands here too, none being zero
    if(now >= armed_) return none;

    // Woken well before the window, so by a notify() from elsewhere.
    // Spinning would burn the whole gap
    if(armed_ - now > duration(prewake_us)) return none;

    // Our own alarm, inside the prewake window
    return armed_;
}

context::time_point context::wait()
{
    // Disarmed: nothing to sleep for
    if(armed_ == none) return none;

    return wait_any();
}

context::time_point context::wait_any()
{
    // Found due by arm(): no alarm to sleep for, though a prewake remainder
    // may be left to spin
    if(due_) due_ = false;
    else notifier_.wait();

    return spin_target();
}

esp_err_t context::init()
{
    gptimer_config_t config{};

    config.clk_src = GPTIMER_CLK_SRC_DEFAULT;
    config.direction = GPTIMER_COUNT_UP;
    config.resolution_hz = resolution_hz;

    esp_err_t ret = gptimer_.init(&config);
    if(ret != ESP_OK) return ret;

    gptimer_event_callbacks_t cbs{};

    cbs.on_alarm = on_alarm;

    ret = gptimer_.register_event_callbacks(&cbs, this);
    if(ret != ESP_OK) return ret;

    ret = gptimer_.enable();
    if(ret != ESP_OK) return ret;

    return gptimer_.start();
}

void context::arm(time_point next)
{
    // NOTE: Only fine granularity is wired here.  A coarse branch is not
    // yet wired up
    if(next == none)
    {
        disarm();
        return;
    }

    // The gptimer count is not esp_timer time: they start at different
    // moments and run off different sources.  So read both back to back,
    // which gives the offset between them, and aim for the same distance
    // ahead on the gptimer count.  Re-synced on every arm, so drift only
    // counts across one wait.  An early or late alarm costs one extra
    // pass, since a poller not yet due simply gets elected again
    uint64_t count = 0;

    const time_point now = clock_type::now();
    gptimer_.get_raw_count(&count);

    const time_point alarm = next - duration(prewake_us);

    // An alarm count already passed never fires.  Arm nothing, so wait()
    // returns right away.  An earlier alarm may still be set though, and
    // would wake us later, so disarm it.  Not needed when the last arm was
    // due too, which already did, or left a spent alarm
    if(alarm <= now)
    {
        if(armed_ != none && !due_)
            ESP_ERROR_CHECK(gptimer_.set_alarm_action(nullptr));

        armed_ = next;
        due_ = true;
        return;
    }

    const uint64_t target = count +
        static_cast<uint64_t>((alarm - now).count());

    gptimer_alarm_config_t config{};

    config.alarm_count = target;
    ESP_ERROR_CHECK(gptimer_.set_alarm_action(&config));

    // The count may have passed 'target' while the alarm was being armed,
    // so treat it as due as above.  The alarm stays set: it may still fire,
    // or have fired already, leaving a pending notify.  That's harmless, it
    // only makes a later wait() wake early once.  Disarming wouldn't save
    // that, since it may have fired already
    gptimer_.get_raw_count(&count);
    armed_ = next;
    due_ = count >= target;
}

void context::disarm()
{
    // Zero armed_ only ever follows a disarm, so skip a repeat one.  Nonzero
    // may still have an alarm set, even a due one from the race above
    if(armed_ == none) return;

    ESP_ERROR_CHECK(gptimer_.set_alarm_action(nullptr));
    armed_ = none;
    due_ = false;
}

}
