#include <embr/ux/scheduler/idf.h>

namespace embr::ux::scheduler::idf {

context::time_point context::wait() const
{
    notifier_.wait();

    if(prewake_us == 0 || armed_ == time_point()) return time_point();

    const time_point now = clock_type::now();

    if(now < armed_ && armed_ - now <= duration(prewake_us)) return armed_;

    return time_point();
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
    if(next == time_point())
    {
        // Zero armed_ only ever follows a disarm, so skip a repeat one
        if(armed_ != time_point())
        {
            ESP_ERROR_CHECK(gptimer_.set_alarm_action(nullptr));
            armed_ = time_point();
        }

        return;
    }

    armed_ = next;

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

    // An alarm count already passed never fires, so wake right away instead
    if(alarm <= now)
    {
        notifier_.notify();
        return;
    }

    const uint64_t target = count +
        static_cast<uint64_t>((alarm - now).count());

    gptimer_alarm_config_t config{};

    config.alarm_count = target;
    ESP_ERROR_CHECK(gptimer_.set_alarm_action(&config));

    // The count may have passed 'target' while the alarm was being armed.
    // Notifying again is harmless if the alarm did fire, the loop just
    // gets one wake
    gptimer_.get_raw_count(&count);
    if(count >= target) notifier_.notify();
}

}
