#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll_one(time_point now)'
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
    void start() { start(Clock::now()); }

    void stop() { next_ = time_point(); }

    constexpr bool due(time_point now) const
    {
        return next_ != time_point() && next_ <= now;
    }

    /// Advances next poll by one period, from the scheduled time rather than
    /// 'now' so there's no drift.  Runs before poll_one, so poll_one may stop() us
    void consume(time_point) { next_ += period_; }
};

}
