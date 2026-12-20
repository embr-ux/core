#pragma once

#include <cassert>
#include <cstdint>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include "../fwd.h"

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
/// 'Bit' of the value at notification index 'Index'.  Other bit users may
/// share the index, working around this one.  Another waiter on the index
/// consuming or clearing 'bit' is undefined behavior.  The loop task sleeps
/// in wait(), anyone else, a timer ISR included, wakes it.  Nothing may
/// notify before the loop task has attached
///
/// Careful with Index 0 on a task which joins threads: esp-idf's
/// pthread_join waits on any notification there, so a bit can end it early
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

    /// Sets the task that sleeps in wait() and gets notified, nothing more.
    /// 'task' needn't be the calling one, so no leftover 'bit' is cleared
    void attach(TaskHandle_t task) { task_ = task; }

    /// Sleeps until notify() or notify_from_isr(), however long it takes.
    /// Clears 'bit' and 'friend_bits', no others, which stay set for their
    /// owners.  Another waiter on this index consuming or clearing 'bit' is
    /// undefined behavior
    /// @tparam friend_bits more bits of this index to wake on and clear along
    /// with 'bit', e.g. those of another user sharing the task.  0, none
    /// @param value receives the notification value at wake, before clearing.
    /// Never 0, since a bit of 'bit' | 'friend_bits' is set.  Only a
    /// snapshot: more bits may land after.  Must not be null
    template <uint32_t friend_bits = 0>
    EMBR_UX_SCHED_INLINE void wait(uint32_t* value) const
    {
        constexpr uint32_t mask = bit | friend_bits;

        // DEBT: allow nullptr like FreeRTOS by staging through a local
        assert(value != nullptr);

        // A notify carrying only bits outside 'mask', other users', wakes us
        // early.  Go back to sleep
        while(xTaskNotifyWaitIndexed(index, 0, mask, value, portMAX_DELAY) != pdTRUE ||
            (*value & mask) == 0)
        {}
    }

    /// @return the notification value at wake, as wait(uint32_t*)
    template <uint32_t friend_bits = 0>
    EMBR_UX_SCHED_FLATTEN uint32_t wait() const
    {
        uint32_t value = 0;

        wait<friend_bits>(&value);

        return value;
    }

    /// As wait(), but gives up once 'timeout' runs out.  To wait forever, use
    /// wait() instead
    /// @param value receives the notification value at wake, or 0 on timeout.
    /// Must not be null
    /// @return true if woken, false on timeout
    template <uint32_t friend_bits = 0>
    bool try_wait_for(TickType_t timeout, uint32_t* value) const
    {
        constexpr uint32_t mask = bit | friend_bits;
        const TickType_t start = xTaskGetTickCount();
        TickType_t remaining = timeout;

        // DEBT: allow nullptr like FreeRTOS by staging through a local
        assert(value != nullptr);

        // A notify carrying only bits outside 'mask', other users', wakes us
        // early.  Go back to sleep for whatever is left of 'timeout'
        for(;;)
        {
            if(xTaskNotifyWaitIndexed(index, 0, mask, value, remaining) == pdTRUE &&
                (*value & mask) != 0)
                return true;

            const TickType_t elapsed = xTaskGetTickCount() - start;

            if(elapsed >= timeout)  { *value = 0; return false; }

            remaining = timeout - elapsed;
        }
    }

    /// @return true if woken, false on timeout
    template <uint32_t friend_bits = 0>
    EMBR_UX_SCHED_FLATTEN bool try_wait_for(TickType_t timeout) const
    {
        uint32_t value = 0;

        return try_wait_for<friend_bits>(timeout, &value);
    }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    /// @tparam bits to set on this index.  A wait only wakes for bits in its
    /// 'bit' | 'friend_bits'
    template <uint32_t bits = bit>
    void notify()
    {
        static_assert(bits != 0, "notify needs at least one bit");
        assert(task_ != nullptr);

        xTaskNotifyIndexed(task_, index, bits, eSetBits);
    }

    /// Wakes the loop from an ISR
    /// @tparam bits as notify()
    /// @return true if a higher priority task was woken, which is what an
    /// ISR callback hands back to request a yield
    /// @remark EMBR_UX_SCHED_INLINE isn't 100% gaurunteed, so we might want a way
    /// to do IRAM_ATTR here.  Probably never an issue though.
    template <uint32_t bits = bit>
    bool EMBR_UX_SCHED_INLINE notify_from_isr()
    {
        static_assert(bits != 0, "notify_from_isr needs at least one bit");
        assert(task_ != nullptr);

        BaseType_t woken = pdFALSE;

        xTaskNotifyIndexedFromISR(task_, index, bits, eSetBits, &woken);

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
