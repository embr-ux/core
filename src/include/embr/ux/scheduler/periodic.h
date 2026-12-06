#pragma once

#include "puller.h"

namespace embr::ux::scheduler {

template <class Derived>
class periodic : public puller<Derived>
{
    time_type next_ = 0;
    const time_type period_;

protected:
    /// @param period ticks between pulls.  Must not be zero
    constexpr explicit periodic(time_type period) : period_(period) {}

public:
    /// Timestamp of next pull, or zero when asleep
    constexpr time_type next() const { return next_; }

    constexpr time_type period() const { return period_; }

    /// First pull comes one period after 'now'
    void start(time_type now) { next_ = now + period_; }

    void stop() { next_ = 0; }

    /// Pulls if due.  Next pull is advanced first, so pull may stop() us
    void wake(time_type now)
    {
        if(next_ == 0 || next_ > now) return;

        next_ += period_;
        this->invoke(now);
    }
};

}
