#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_type now)'
class periodic : public poller_base
{
    time_type next_ = 0;
    const time_type period_;

protected:
    /// @param period ticks between polls.  Must not be zero
    constexpr explicit periodic(time_type period) : period_(period) {}

public:
    /// Timestamp of next poll, or zero when asleep
    constexpr time_type next() const { return next_; }

    constexpr time_type period() const { return period_; }

    /// First poll comes one period after 'now'
    void start(time_type now) { next_ = now + period_; }

    void stop() { next_ = 0; }

    /// When due, next poll is advanced right away so poll may stop() us
    bool due(time_type now)
    {
        if(next_ == 0 || next_ > now) return false;

        next_ += period_;
        return true;
    }

    void ran(time_type) {}
};

}
