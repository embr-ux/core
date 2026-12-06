#pragma once

#include <sdkconfig.h>

#include <embr/ux/scheduler/context.h>
#include <embr/ux/scheduler/freertos.h>

#include <embr/platform/esp-idf/gptimer.h>

#include <estd/chrono.h>

namespace embr::ux::scheduler::idf {

/// context on esp_timer time, which arms an esp-idf gptimer to wake the loop.
/// Fine granularity: the alarm fires an ISR which notifies the task running
/// the loop.  With CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US the alarm fires that
/// much early and wait() spins up to the elected time, see prewake_us.
/// The loop looks like:
///
///     ctx.start();
///     ctx.poll(a);
///     ctx.arm(ctx.elected());
///     ctx.wait();
///
/// and runs in a task bootstrapped with
///
///     void loop(idf::context& ctx);
///     freertos::notifier::start<idf::context, loop>(ctx, "loop", 4096, priority);
class context : public scheduler::context<estd::chrono::esp_clock>
{
    using clock_type = estd::chrono::esp_clock;

    freertos::notifier notifier_{};
    esp_idf::gptimer gptimer_{};

    /// What arm() was last asked for, which wait() spins up to.  Only the
    /// loop task touches it
    time_point armed_{};

    static bool on_alarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
    {
        return static_cast<context*>(user_ctx)->notifier_.notify_from_isr();
    }

public:
    static constexpr std::uint32_t resolution_hz = 1000000;

    /// How early the alarm fires ahead of the armed time, which wait() then
    /// spins away.  Fixed at build time by Kconfig, see its help for the
    /// accuracy versus spin-wait tradeoff
    static constexpr std::uint32_t prewake_us = CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US;

    static_assert(clock_type::period::num == 1 &&
        clock_type::period::den == resolution_hz,
        "esp_clock is microseconds, so the gptimer must run at 1 MHz");

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  Call from the task that runs the loop, unless it was made
    /// by freertos::notifier::start, which does this for you
    void attach() { notifier_.attach(); }

    /// Sleeps until the alarm or notify().  If woken within prewake_us of the
    /// armed time, busy-waits until that time so the caller runs on the mark.
    /// Lives here rather than in arm() because only after the wake is there
    /// anything to spin for, and a wake from notify() far from the armed
    /// time must return at once
    void wait()
    {
        notifier_.wait();

        if(prewake_us == 0 || armed_ == time_point()) return;

        const time_point now = clock_type::now();

        if(now < armed_ && armed_ - now <= duration(prewake_us))
        {
            while(clock_type::now() < armed_) {}
        }
    }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify() { notifier_.notify(); }

    /// The notifier underneath, for anything the forwards above don't cover
    freertos::notifier& notifier() { return notifier_; }

    /// Creates, enables and starts the gptimer.  Call before anything arms it
    esp_err_t init()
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

    /// Wakes the loop at 'next' less prewake_us, or disarms when zero.  Past
    /// due, or within prewake_us of due, wakes it right away.  wait() then
    /// spins the remainder
    /// @param next esp_timer time, typically from elected()
    void arm(time_point next)
    {
        armed_ = next;

        // NOTE: Only fine granularity is wired here.  A coarse branch is not
        // yet wired up
        if(next == time_point())
        {
            ESP_ERROR_CHECK(gptimer_.set_alarm_action(nullptr));
            return;
        }

        // The gptimer count is not esp_timer time: they start at different
        // moments and run off different sources.  So read both back to back,
        // which gives the offset between them, and aim for the same distance
        // ahead on the gptimer count.  Re-synced on every arm, so drift only
        // counts across one wait.  An early or late alarm costs one extra
        // pass, since a poller not yet due simply gets elected again
        std::uint64_t count = 0;

        const time_point now = clock_type::now();
        gptimer_.get_raw_count(&count);

        const time_point alarm = next - duration(prewake_us);

        // An alarm count already passed never fires, so wake right away instead
        if(alarm <= now)
        {
            notifier_.notify();
            return;
        }

        const std::uint64_t target = count +
            static_cast<std::uint64_t>((alarm - now).count());

        gptimer_alarm_config_t config{};

        config.alarm_count = target;
        ESP_ERROR_CHECK(gptimer_.set_alarm_action(&config));

        // The count may have passed 'target' while the alarm was being armed.
        // Notifying again is harmless if the alarm did fire, the loop just
        // gets one wake
        gptimer_.get_raw_count(&count);
        if(count >= target) notifier_.notify();
    }
};

}
