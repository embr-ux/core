#pragma once

#include "notifier.h"

namespace embr::ux::scheduler::freertos {

namespace detail {

template <UBaseType_t index_, unsigned bit_>
template <uint32_t bits>
EMBR_UX_SCHED_INLINE bool notifier<index_, bit_>::wait_any(
    uint32_t* value, TickType_t timeout)
{
    return xTaskNotifyWaitIndexed(index, 0, bits, value, timeout) == pdTRUE;
}

template <UBaseType_t index_, unsigned bit_>
template <uint32_t friend_bits>
uint32_t notifier<index_, bit_>::wait()
{
    constexpr uint32_t mask = bit | friend_bits;
    uint32_t value = 0;

    // A notify carrying only bits outside 'mask', other users', wakes us
    // early.  Go back to sleep
    while(!wait_any<mask>(&value, portMAX_DELAY) || (value & mask) == 0);

    return value;
}

template <UBaseType_t index_, unsigned bit_>
template <uint32_t friend_bits>
uint32_t notifier<index_, bit_>::wait(TickType_t timeout)
{
    constexpr uint32_t mask = bit | friend_bits;
    uint32_t value = 0;
    const TickType_t start = xTaskGetTickCount();
    TickType_t remaining = timeout;

    // A notify carrying only bits outside 'mask', other users', wakes us
    // early.  Go back to sleep for whatever is left of 'timeout'
    for(;;)
    {
        if(wait_any<mask>(&value, remaining) && (value & mask) != 0)
            return value;

        const TickType_t elapsed = xTaskGetTickCount() - start;

        if(elapsed >= timeout)  return 0;

        remaining = timeout - elapsed;
    }
}

}

}
