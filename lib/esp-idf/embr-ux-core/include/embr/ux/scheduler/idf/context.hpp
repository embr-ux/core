#pragma once

#include "context.h"

#include <embr/ux/scheduler/freertos/notifier.hpp>

namespace embr::ux::scheduler::idf {

template <uint32_t friend_bits>
auto context::wait(uint32_t* notified) -> time_point
{
    // Disarmed: nothing to sleep for
    if(armed_ == none) return none;

    return wait_any<friend_bits>(notified);
}

template <uint32_t friend_bits>
auto context::wait_any(uint32_t* notified) -> time_point
{
    // Found due by arm(): no alarm to sleep for, though a prewake remainder
    // may be left to spin
    if(due_) due_ = false;
    else if(notified)
        *notified = notifier_.wait<friend_bits>();
    else
        notifier_.wait<friend_bits>();

    return next_target();
}


}
