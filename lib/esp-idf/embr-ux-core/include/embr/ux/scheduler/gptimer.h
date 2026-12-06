#pragma once

#include <embr/ux/scheduler/freertos.h>

#include <embr/platform/esp-idf/gptimer.h>

namespace embr::ux::scheduler::gptimer {

/// Fine granularity timing on an esp-idf gptimer: the timer alarm fires an
/// ISR which notifies the task running the loop.  Timestamps are microseconds,
/// matching the 1 MHz timer ticks
/// @tparam Derived supplies 'void run()', the loop which feeds the pollers
template <class Derived>
class context : public freertos::context<Derived>
{
    esp_idf::gptimer timer_{};

    static bool on_alarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
    {
        return static_cast<context*>(user_ctx)->notify_from_isr();
    }

public:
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

        esp_err_t ret = timer_.init(&config);
        if(ret != ESP_OK) return ret;

        gptimer_event_callbacks_t cbs{};

        cbs.on_alarm = on_alarm;

        ret = timer_.register_event_callbacks(&cbs, this);
        if(ret != ESP_OK) return ret;

        ret = timer_.enable();
        if(ret != ESP_OK) return ret;

        // Time zero is off-limits, so start counting from 1
        ret = timer_.set_raw_count(1);
        if(ret != ESP_OK) return ret;

        return timer_.start();
    }

    time_type now() const
    {
        uint64_t count = 0;

        timer_.get_raw_count(&count);
        return time_type(duration_type(static_cast<std::int64_t>(count)));
    }

    /// Arms the timer alarm for 'next', or disarms it when zero
    void arm(time_type next)
    {
        // NOTE: Only fine granularity is wired here.  A coarse branch is not
        // yet wired up
        if(next == time_type())
        {
            ESP_ERROR_CHECK(timer_.set_alarm_action(nullptr));
            return;
        }

        // An alarm count already passed never fires, so wake right away instead
        if(next <= now())
        {
            this->notify();
            return;
        }

        gptimer_alarm_config_t config{};

        config.alarm_count = static_cast<std::uint64_t>(next.time_since_epoch().count());
        ESP_ERROR_CHECK(timer_.set_alarm_action(&config));

        // The count may have passed 'next' while the alarm was being armed.
        // Notifying again is harmless if the alarm did fire, the loop just
        // gets one wake
        if(next <= now()) this->notify();
    }
};

}
