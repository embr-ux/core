#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Fires once per schedule().  It may be rescheduled at any time, poll_one
/// included, where schedule(next() + d) gives a drift-free repeat.
/// Inherit and supply 'void poll_one(time_point now)'
template <class Clock>
class alarm : public poller_base
{
public:
    using time_point = typename Clock::time_point;

private:
    time_point next_{};

protected:
    constexpr alarm() = default;

public:
    /// When it is due, or zero when asleep.  Still the due time during
    /// poll_one
    constexpr time_point next() const { return next_; }

    /// Quasi-re-entrant: poll_one may call this to reschedule itself, and a
    /// time after 'now' survives last_run.  Not thread safe
    /// @param when zero cancels
    void schedule(time_point when) { next_ = when; }

    /// Zeroing next is all it takes
    void cancel() { next_ = time_point(); }

    constexpr bool due(time_point now) const
    {
        return next_ != time_point() && next_ <= now;
    }

    /// Runs after poll_one.  Clears next so it fires only once, unless
    /// poll_one rescheduled it past 'now'.  Edge case: a reschedule still at
    /// or before 'now', i.e. fallen far behind, is cleared too rather than
    /// firing again to catch up
    void last_run(time_point now)
    {
        if(next_ <= now) next_ = time_point();
    }
};

}
