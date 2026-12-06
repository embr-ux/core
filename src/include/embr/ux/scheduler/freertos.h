#pragma once

#include "context.h"

#include <embr/platform/esp-idf/gptimer.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace embr::ux::scheduler::freertos {

/// Fine granularity context on an esp-idf gptimer: the timer alarm fires an
/// ISR which notifies the task running the loop.  Timestamps are timer ticks
template <class... Pollers>
class context : public scheduler::context<context<Pollers...>, Pollers...>
{
    using base_type = scheduler::context<context<Pollers...>, Pollers...>;

    esp_idf::gptimer timer_{};
    TaskHandle_t task_ = nullptr;

    static void bootstrap(void* arg)
    {
        static_cast<context*>(arg)->run();
    }

    static bool on_alarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
    {
        BaseType_t woken = pdFALSE;
        context* c = static_cast<context*>(user_ctx);

        vTaskNotifyGiveFromISR(c->task_, &woken);

        return woken == pdTRUE;
    }

public:
    static constexpr std::uint32_t resolution_hz = 1000000;

    explicit context(Pollers&... pollers) : base_type(pollers...) {}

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

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  Call from the task that runs the loop
    void attach() { task_ = xTaskGetCurrentTaskHandle(); }

    time_type now() const
    {
        uint64_t count = 0;

        timer_.get_raw_count(&count);
        return count;
    }

    /// Arms the timer alarm for 'next', or disarms it when zero
    void arm(time_type next)
    {
        // NOTE: Only fine granularity is wired here.  A coarse branch is not
        // yet wired up
        if(next == 0)
        {
            ESP_ERROR_CHECK(timer_.set_alarm_action(nullptr));
            return;
        }

        // An alarm count already passed never fires, so wake right away instead
        // DEBT: Tiny window between this check and the alarm being armed
        if(next <= now())
        {
            notify();
            return;
        }

        gptimer_alarm_config_t config{};

        config.alarm_count = next;
        ESP_ERROR_CHECK(timer_.set_alarm_action(&config));
    }

    /// Sleeps until the timer alarm or notify()
    void wait() { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify()
    {
        if(task_ != nullptr) xTaskNotifyGive(task_);
    }

    /// Binds the calling task, then runs the loop forever
    void run()
    {
        attach();
        base_type::run();
    }

    /// Creates the one tiny bootstrap task, whose only job is to run the loop.
    /// Any other task creation and lifecycle is up to the caller.  Call init()
    /// first
    /// @param stack_depth in bytes
    /// @return pdPASS on success
    BaseType_t start(const char* name, uint32_t stack_depth, UBaseType_t priority,
        TaskHandle_t* handle = nullptr)
    {
        return xTaskCreate(bootstrap, name, stack_depth, this, priority, handle);
    }
};


}
