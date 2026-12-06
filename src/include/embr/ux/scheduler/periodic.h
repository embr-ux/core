#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_type now)'
class periodic : public poller_base
{
    time_type next_{};
    const duration_type period_;

protected:
    /// @param period time between polls.  Must not be zero
    constexpr explicit periodic(duration_type period) : period_(period) {}

public:
    /// Timestamp of next poll, or zero when asleep
    constexpr time_type next() const { return next_; }

    constexpr duration_type period() const { return period_; }

    /// First poll comes one period after 'now'
    void start(time_type now) { next_ = now + period_; }

    void stop() { next_ = time_type(); }

    /// When due, next poll is advanced right away so poll may stop() us
    bool due(time_type now)
    {
        if(next_ == time_type() || next_ > now) return false;

        next_ += period_;
        return true;
    }

    void ran(time_type) {}
};

}
