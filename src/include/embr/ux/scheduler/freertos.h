#pragma once

#include "context.h"

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace embr::ux::scheduler::freertos {

/// Sleeps and wakes through FreeRTOS task notifications.  Supplies everything
/// but timing: Derived still needs 'time_type now()' and
/// 'void arm(time_type next)', typically from a hardware timer whose alarm
/// calls notify_from_isr()
/// @tparam Derived supplies 'void run()', the loop which feeds the pollers
template <class Derived>
class context : public scheduler::context<Derived>
{
    TaskHandle_t task_ = nullptr;

    static void bootstrap(void* arg)
    {
        Derived* derived = static_cast<Derived*>(arg);

        derived->attach();
        derived->run();
    }

public:
    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  start() does this for you, otherwise call it from the task
    /// that runs the loop
    void attach() { task_ = xTaskGetCurrentTaskHandle(); }

    /// Sleeps until notify() or notify_from_isr()
    void wait() { ulTaskNotifyTake(pdTRUE, portMAX_DELAY); }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify()
    {
        if(task_ != nullptr) xTaskNotifyGive(task_);
    }

    /// Wakes the loop from an ISR
    /// @return true if a higher priority task was woken, which is what an
    /// ISR callback hands back to request a yield
    bool notify_from_isr()
    {
        if(task_ == nullptr) return false;

        BaseType_t woken = pdFALSE;

        vTaskNotifyGiveFromISR(task_, &woken);

        return woken == pdTRUE;
    }

    /// Creates the one tiny bootstrap task, whose only job is to bind itself
    /// via attach() and call Derived::run().  Any other task creation and
    /// lifecycle is up to the caller
    /// @param stack_depth in bytes
    /// @return pdPASS on success
    BaseType_t start(const char* name, uint32_t stack_depth, UBaseType_t priority,
        TaskHandle_t* handle = nullptr)
    {
        return xTaskCreate(bootstrap, name, stack_depth, static_cast<Derived*>(this),
            priority, handle);
    }
};

}
