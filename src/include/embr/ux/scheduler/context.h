#pragma once

#include "concepts.h"
#include "fwd.h"
#include "poller.h"

namespace embr::ux::scheduler {

namespace detail {

/// Smaller of the two, with zero (asleep) never winning
constexpr time_type min_nonzero(time_type a, time_type b)
{
    return a == time_type() ? b : (b == time_type() ? a : (b < a ? b : a));
}

}

/// Elects when to wake next across pollers.  The caller owns every poller and
/// the loop, and feeds the pollers in one at a time.  One pass looks like:
///
///     ctx.begin();
///     ctx.poll(a);
///     ctx.poll(b);
///     ctx.end();
///
/// The platform supplies timing through Derived:
///  - 'time_type now()'
///  - 'void arm(time_type next)'
template <class Derived>
class context
{
    time_type now_{};
    time_type next_{};

    constexpr Derived& derived() { return static_cast<Derived&>(*this); }

public:
    /// Opens a pass: stamps the time every poller in it will see, and
    /// forgets the previous election
    /// @return the stamped time
    time_type begin()
    {
        now_ = derived().now();
        next_ = time_type();

        return now_;
    }

    /// Gives 'p' its chance to run via wake() (helpers decide whether they
    /// are due, and opportunistic ones stamp their own last run), then
    /// folds its next timestamp into the election.  Folding comes after the
    /// run so a poller which reschedules itself is seen
    template <ESTD_CPP_CONCEPT(concepts::Schedulable) P>
    void poll(P& p)
    {
        scheduler::wake(p, now_);

        next_ = detail::min_nonzero(next_, p.next());
    }

    /// Earliest nonzero next timestamp among the pollers fed since begin(), or
    /// zero if all are asleep
    constexpr time_type next() const { return next_; }

    /// Closes a pass: arms for the elected timestamp
    // TODO: Fine vs coarse granularity diverges here.  Fine elects the exact
    // next timestamp and the timer is armed for precisely that.  Coarse would
    // be tick based, with no hardware timer capture.  A fine event arriving
    // after a coarse wake must still be respected, so election has to stay
    // correct against fine timestamps either way
    void end() { derived().arm(next_); }
};

}
