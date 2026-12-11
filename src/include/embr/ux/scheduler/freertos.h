#pragma once

#include <cassert>
#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#if ESP_PLATFORM
#include <sdkconfig.h>
#endif

// Kconfig picks these on esp-idf.  Elsewhere, define them before including,
// or take the defaults, which match the Kconfig ones
#ifndef EMBR_UX_SCHEDULER_NOTIFY_INDEX
#ifdef CONFIG_EMBR_UX_SCHEDULER_NOTIFY_INDEX
#define EMBR_UX_SCHEDULER_NOTIFY_INDEX CONFIG_EMBR_UX_SCHEDULER_NOTIFY_INDEX
#else
#define EMBR_UX_SCHEDULER_NOTIFY_INDEX 0
#endif
#endif

#ifndef EMBR_UX_SCHEDULER_NOTIFY_BIT
#ifdef CONFIG_EMBR_UX_SCHEDULER_NOTIFY_BIT
#define EMBR_UX_SCHEDULER_NOTIFY_BIT CONFIG_EMBR_UX_SCHEDULER_NOTIFY_BIT
#else
#define EMBR_UX_SCHEDULER_NOTIFY_BIT 0
#endif
#endif

namespace embr::ux::scheduler::freertos {

namespace detail {

/// Sleeps and wakes one task through FreeRTOS task notifications, as bit
/// 'Bit' of the value at notification index 'Index', so other bit users can
/// share the index.  The loop task sleeps in wait(), anyone else, a timer ISR
/// included, wakes it.  Nothing may notify before the loop task has attached
template <UBaseType_t Index, unsigned Bit>
class notifier
{
    static_assert(Index < configTASK_NOTIFICATION_ARRAY_ENTRIES,
        "notifier index must be below configTASK_NOTIFICATION_ARRAY_ENTRIES: raise FREERTOS_TASK_NOTIFICATION_ARRAY_ENTRIES in sdkconfig");
    static_assert(Bit < 32, "notifier bit must be 0..31");

    TaskHandle_t task_ = nullptr;

    template <class T, void (*Run)(T&)>
    static void bootstrap(void* arg)
    {
        T& t = *static_cast<T*>(arg);

        t.attach();
        Run(t);
    }

public:
    static constexpr UBaseType_t index = Index;
    static constexpr uint32_t bit = uint32_t(1) << Bit;

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified, dropping any 'bit' left from before.  start() does this for
    /// you, otherwise call it from the task that runs the loop
    void attach()
    {
        task_ = xTaskGetCurrentTaskHandle();
        ulTaskNotifyValueClearIndexed(nullptr, index, bit);
    }

    /// Sleeps until notify() or notify_from_isr().  Clears 'bit' and no other.
    /// Woken by other bits only, sleeps on
    void wait() const
    {
        uint32_t value = 0;

        // Look before blocking: another waiter on this index may have
        // consumed the pending state while leaving 'bit' set, which a
        // blocking wait alone would sleep through
        if(xTaskNotifyWaitIndexed(index, 0, bit, &value, 0) == pdFALSE &&
            (value & bit) != 0)
            ulTaskNotifyValueClearIndexed(nullptr, index, bit);

        while((value & bit) == 0)
            xTaskNotifyWaitIndexed(index, 0, bit, &value, portMAX_DELAY);
    }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify()
    {
        assert(task_ != nullptr);

        xTaskNotifyIndexed(task_, index, bit, eSetBits);
    }

    /// Wakes the loop from an ISR
    /// @return true if a higher priority task was woken, which is what an
    /// ISR callback hands back to request a yield
    // TODO: Could be IRAM_ATTR and inlined, see idf::context::on_alarm
    bool notify_from_isr()
    {
        assert(task_ != nullptr);

        BaseType_t woken = pdFALSE;

        xTaskNotifyIndexedFromISR(task_, index, bit, eSetBits, &woken);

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

/// The scheduler's notifier, on the Kconfig chosen index and bit
using notifier = detail::notifier<EMBR_UX_SCHEDULER_NOTIFY_INDEX, EMBR_UX_SCHEDULER_NOTIFY_BIT>;

}
