#pragma once

#include "concepts.h"
#include "fwd.h"
#include "poller.h"

#include <type_traits>
#include <utility>

namespace embr::ux::scheduler {

namespace detail {

/// Smaller of the two, with zero (asleep) never winning
template <class TimePoint>
constexpr TimePoint min_nonzero(TimePoint a, TimePoint b)
{
    return a == TimePoint() ? b : (b == TimePoint() ? a : (b < a ? b : a));
}

/// For a wake which comes up to 'prewake' ahead of 'armed', so the caller
/// spins out the remainder itself
/// @return 'armed' when 'now' is short of it by no more than 'prewake',
/// otherwise zero: nothing to spin
template <class TimePoint, class Duration>
constexpr TimePoint spin_target(TimePoint armed, TimePoint now, Duration prewake)
{
    // At or past the target, or 'armed' is stale: nothing to spin.  Zero
    // (disarmed) lands here too, being earliest
    if(now >= armed) return TimePoint();

    // Woken well before the window, so not by the prewake alarm.  Spinning
    // would burn the whole gap.  Zero prewake lands here too
    if(armed - now > prewake) return TimePoint();

    // Inside the prewake window
    return armed;
}

}

/// Elects when to wake next across pollers.  The caller owns every poller and
/// the loop, and feeds the pollers in one at a time.  One pass looks like:
///
///     ctx.start();
///     ctx.poll_one(a);
///     ctx.poll_one(b);
///     wake_at(ctx.elected());
///
/// Sleeping, waking and arming are the caller's business: context only
/// reads the Clock and elects.
/// @tparam Clock std style, see concepts.h.  Pollers must be on the same one
template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
class context
{
public:
    using clock = Clock;
    using time_point = typename Clock::time_point;
    using duration = typename Clock::duration;

    /// Zero time point, meaning asleep, disarmed or not yet started
    static constexpr time_point none = time_point();

private:
    time_point now_{};
    time_point next_{};

public:
    /// The current pass's stamped time, or zero until the first start()
    constexpr time_point now() const { return now_; }

    /// Opens a pass: stamps the time every poller in it will see, and
    /// forgets the previous election
    /// @return the stamped time
    time_point start()
    {
        now_ = Clock::now();
        next_ = none;

        return now_;
    }

    /// Gives 'p' its chance to run via wake() (helpers decide whether they
    /// are due and take the slot off their schedule, opportunistic ones stamp
    /// their own last run), then folds its next timestamp into the election.
    /// Folding comes after the run so a poller which reschedules itself is
    /// seen. Extra arguments are forwarded only to p.poll_one(now, ...)
    /// when due. The context does not retain them.
    template <class P, class... Args>
#if __cpp_concepts
        requires concepts::Schedulable<P, Args...>
#endif
    void poll_one(P& p, Args&&... args)
    {
        static_assert(std::is_same<typename P::time_point, time_point>::value,
            "poller and context must share a Clock");

        scheduler::wake(p, now_, std::forward<Args>(args)...);

        next_ = detail::min_nonzero(next_, p.next());
    }

    /// Read only, so ask as often as needed
    /// @return the earliest nonzero next timestamp among the pollers fed
    /// since start(), or zero if all are asleep
    // TODO: Fine vs coarse granularity diverges here.  Fine elects the exact
    // next timestamp and the timer is armed for precisely that.  Coarse would
    // be tick based, with no hardware timer capture.  A fine event arriving
    // after a coarse wake must still be respected, so election has to stay
    // correct against fine timestamps either way
    constexpr time_point elected() const { return next_; }
};

}
