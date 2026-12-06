#pragma once

#include <embr/ux/scheduler/freertos.h>
#include <embr/ux/scheduler/fwd.h>

#include <embr/platform/esp-idf/gptimer.h>

namespace embr::ux::scheduler::gptimer {

/// Fine granularity Timer on an esp-idf gptimer: the alarm fires an ISR which
/// wakes the loop through 'notifier'.  Timestamps are microseconds, matching
/// the 1 MHz timer ticks
class timer
{
    esp_idf::gptimer gptimer_{};
    freertos::notifier& notifier_;

    static bool on_alarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
    {
        return static_cast<timer*>(user_ctx)->notifier_.notify_from_isr();
    }

public:
    /// @param notifier wakes the loop, must outlive us
    explicit timer(freertos::notifier& notifier) : notifier_(notifier) {}

    static constexpr std::uint32_t resolution_hz = 1000000;
    static_assert(timer_clock::period::num == 1 &&
        timer_clock::period::den == resolution_hz,
        "time_type is microseconds, so the timer must run at 1 MHz");

    /// Creates, enables and starts the timer.  Call before anything arms it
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

        // Time zero is off-limits, so start counting from 1
        ret = gptimer_.set_raw_count(1);
        if(ret != ESP_OK) return ret;

        return gptimer_.start();
    }

    time_type now() const
    {
        uint64_t count = 0;

        gptimer_.get_raw_count(&count);
        return time_type(duration_type(static_cast<std::int64_t>(count)));
    }

    /// Arms the timer alarm for 'next', or disarms it when zero
    void arm(time_type next)
    {
        // NOTE: Only fine granularity is wired here.  A coarse branch is not
        // yet wired up
        if(next == time_type())
        {
            ESP_ERROR_CHECK(gptimer_.set_alarm_action(nullptr));
            return;
        }

        // An alarm count already passed never fires, so wake right away instead
        if(next <= now())
        {
            notifier_.notify();
            return;
        }

        gptimer_alarm_config_t config{};

        config.alarm_count = static_cast<std::uint64_t>(next.time_since_epoch().count());
        ESP_ERROR_CHECK(gptimer_.set_alarm_action(&config));

        // The count may have passed 'next' while the alarm was being armed.
        // Notifying again is harmless if the alarm did fire, the loop just
        // gets one wake
        if(next <= now()) notifier_.notify();
    }
};

}
