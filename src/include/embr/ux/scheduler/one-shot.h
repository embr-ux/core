#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_type now)'
class one_shot : public poller_base
{
    time_type next_{};

protected:
    constexpr one_shot() = default;

public:
    /// Timestamp of the pending poll, or zero when asleep
    constexpr time_type next() const { return next_; }

    /// Quasi-re-entrant: poll may call this to reschedule itself, since next
    /// is cleared before poll runs.  Not thread safe
    /// @param when zero cancels
    void schedule(time_type when) { next_ = when; }

    /// Zeroing next is all it takes
    void cancel() { next_ = time_type(); }

    /// When due, next is cleared right away so it polls only once
    bool due(time_type now)
    {
        if(next_ == time_type() || next_ > now) return false;

        next_ = time_type();
        return true;
    }

    void ran(time_type) {}
};

}
