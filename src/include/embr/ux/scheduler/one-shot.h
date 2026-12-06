#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_point now)'
template <class Clock>
class one_shot : public poller_base
{
public:
    using time_point = typename Clock::time_point;

private:
    time_point next_{};

protected:
    constexpr one_shot() = default;

public:
    /// Timestamp of the pending poll, or zero when asleep
    constexpr time_point next() const { return next_; }

    /// Quasi-re-entrant: poll may call this to reschedule itself, since next
    /// is cleared before poll runs.  Not thread safe
    /// @param when zero cancels
    void schedule(time_point when) { next_ = when; }

    /// Zeroing next is all it takes
    void cancel() { next_ = time_point(); }

    constexpr bool due(time_point now) const
    {
        return next_ != time_point() && next_ <= now;
    }

    /// Clears next so it polls only once.  Runs before poll, so poll may
    /// schedule() again
    void consume(time_point) { next_ = time_point(); }

    void ran(time_point) {}
};

}
