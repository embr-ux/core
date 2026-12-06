#pragma once

#include "concepts.h"
#include "fwd.h"
#include "poller.h"

#include <tuple>

namespace embr::ux::scheduler {

namespace detail {

/// Smaller of the two, with zero (asleep) never winning
constexpr time_type min_nonzero(time_type a, time_type b)
{
    return a == 0 ? b : (b == 0 ? a : (b < a ? b : a));
}

}

/// Elects when to wake next across a fixed set of pollers.  The platform
/// supplies timing through Derived:
///  - 'time_type now()'
///  - 'void arm(time_type next)'
///  - 'void wait()'
/// @tparam Pollers each is held by reference, so they must outlive the context
template <class Derived, ESTD_CPP_CONCEPT(concepts::Schedulable) ...Pollers>
class context
{
    std::tuple<Pollers&...> pollers_;

    constexpr Derived& derived() { return static_cast<Derived&>(*this); }

protected:
    constexpr explicit context(Pollers&... pollers) : pollers_(pollers...) {}

public:
    /// Earliest nonzero next timestamp across all pollers, or zero if all are
    /// asleep
    // TODO: Fine vs coarse granularity diverges here.  Fine elects the exact
    // next timestamp and the timer is armed for precisely that.  Coarse would
    // be tick based, with no hardware timer capture.  A fine event arriving
    // after a coarse wake must still be respected, so election has to stay
    // correct against fine timestamps either way
    time_type elect() const
    {
        time_type result = 0;

        std::apply([&](const Pollers&... p)
        {
            ((result = detail::min_nonzero(result, p.next())), ...);
        }, pollers_);

        return result;
    }

    /// One pass of the loop: sleep until the timer notification, then give
    /// every poller the chance to run via wake() (helpers decide whether they
    /// are due, and opportunistic ones stamp their own last run), then re-arm
    /// the timer for the new minimum
    void run_once()
    {
        derived().wait();

        const time_type now = derived().now();

        std::apply([&](Pollers&... p)
        {
            (scheduler::wake(p, now), ...);
        }, pollers_);

        derived().arm(elect());
    }

    /// Arms for whatever is already scheduled, then loops forever
    void run()
    {
        derived().arm(elect());

        for(;;) run_once();
    }
};


}
