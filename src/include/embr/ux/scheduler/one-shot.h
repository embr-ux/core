#pragma once

#include "puller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void pull(time_type now)'
class one_shot : public puller_base
{
    time_type next_ = 0;

protected:
    constexpr one_shot() = default;

public:
    /// Timestamp of the pending pull, or zero when asleep
    constexpr time_type next() const { return next_; }

    /// Quasi-re-entrant: pull may call this to reschedule itself, since next
    /// is cleared before pull runs.  Not thread safe
    /// @param when zero cancels
    void schedule(time_type when) { next_ = when; }

    /// Zeroing next is all it takes
    void cancel() { next_ = 0; }

    /// When due, next is cleared right away so it pulls only once
    bool due(time_type now)
    {
        if(next_ == 0 || next_ > now) return false;

        next_ = 0;
        return true;
    }

    void ran(time_type) {}
};

}
