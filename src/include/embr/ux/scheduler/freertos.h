#pragma once

#include <cassert>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace embr::ux::scheduler::freertos {

/// Sleeps and wakes one task through FreeRTOS task notifications.  The loop
/// task sleeps in wait(), anyone else, a timer ISR included, wakes it.
/// Nothing may notify before the loop task has attached
class notifier
{
    TaskHandle_t task_ = nullptr;

    template <class T, void (*Run)(T&)>
    static void bootstrap(void* arg)
    {
        T& t = *static_cast<T*>(arg);

        t.attach();
        Run(t);
    }

public:
    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  start() does this for you, otherwise call it from the task
    /// that runs the loop
    void attach() { task_ = xTaskGetCurrentTaskHandle(); }

    /// Sleeps until notify() or notify_from_isr()
    void wait() const { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify()
    {
        assert(task_ != nullptr);

        xTaskNotifyGive(task_);
    }

    /// Wakes the loop from an ISR
    /// @return true if a higher priority task was woken, which is what an
    /// ISR callback hands back to request a yield
    // TODO: Could be IRAM_ATTR and inlined, see idf::context::on_alarm
    bool notify_from_isr()
    {
        assert(task_ != nullptr);

        BaseType_t woken = pdFALSE;

        vTaskNotifyGiveFromISR(task_, &woken);

        return woken == pdTRUE;
    }

    /// Creates the one tiny bootstrap task, whose only job is to call
    /// t.attach() then Run(t), the caller's loop.  T is anything with an
    /// attach(): a notifier, or a context that forwards it.  't' must outlive
    /// the task.  Any other task creation and lifecycle is up to the caller
    /// @param stack_depth in bytes
    /// @return pdPASS on success
    template <class T, void (*Run)(T&)>
    static BaseType_t start(T& t, const char* name, uint32_t stack_depth,
        UBaseType_t priority, TaskHandle_t* handle = nullptr)
    {
        return xTaskCreate(bootstrap<T, Run>, name, stack_depth, &t, priority, handle);
    }
};

}
