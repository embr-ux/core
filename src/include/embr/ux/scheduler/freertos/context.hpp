#pragma once

#include "context.h"

#include "../context.h"

namespace embr::ux::scheduler::freertos {

template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
auto context<Clock>::next_target() const -> time_point
{
    // From here the return means "spin until", not what's armed.  With no
    // prewake the alarm fires right on the target, so there's never a
    // remainder.  The window test below can't pass then either, this just
    // skips the clock read
    if(prewake == prewake_type::zero()) return none;

    const time_point now = clock::now();

    // armed_ may be stale, since a fired alarm doesn't clear it, and a wake
    // well ahead of the window came from a notify() elsewhere.  Neither
    // spins: only our own alarm inside the window does
    return scheduler::detail::spin_target(armed_, now, prewake);
}


template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
template <uint32_t friend_bits>
EMBR_UX_SCHED_INLINE auto context<Clock>::wait(uint32_t* notified) -> time_point
{
    // Disarmed: nothing to sleep for
    if(armed_ == none) return none;

    return wait_any<friend_bits>(notified);
}

template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
template <uint32_t friend_bits>
EMBR_UX_SCHED_INLINE auto context<Clock>::wait_any(uint32_t* notified) -> time_point
{
    // Found due by arm(): no alarm to sleep for, though a prewake remainder
    // may be left to spin
    if(due_) due_ = false;
    else
        *notified = notifier_.wait<friend_bits>();

    return next_target();
}

}
