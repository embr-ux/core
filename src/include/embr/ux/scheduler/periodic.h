#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_point now)'
template <class Clock>
class periodic : public poller_base
{
public:
    using time_point = typename Clock::time_point;
    using duration = typename Clock::duration;

private:
    time_point next_{};
    const duration period_;

protected:
    /// @param period time between polls.  Must not be zero
    constexpr explicit periodic(duration period) : period_(period) {}

public:
    /// Timestamp of next poll, or zero when asleep
    constexpr time_point next() const { return next_; }

    constexpr duration period() const { return period_; }

    /// First poll comes one period after 'now'
    void start(time_point now) { next_ = now + period_; }

    void stop() { next_ = time_point(); }

    /// When due, next poll is advanced right away so poll may stop() us
    bool due(time_point now)
    {
        if(next_ == time_point() || next_ > now) return false;

        next_ += period_;
        return true;
    }

    void ran(time_point) {}
};

}
