#pragma once

#include "fwd.h"

#include <cassert>

namespace embr::ux::animator {

/// Timing and lifecycle shared by every animator, whatever its Scalar.
/// Not a poller itself: an opportunistic poller driving a list of these calls
/// step() on each, so the scheduler stays as it is
class animator_base
{
    time_point start_{};
    duration duration_;
    loop_modes mode_;
    bool running_ = false;

protected:
    /// @param duration time for one pass from start to end.  Must not be zero
    animator_base(duration duration, loop_modes mode = loop_modes::once) :
        duration_(duration),
        mode_(mode)
    {
        assert(duration > duration::zero());
    }

    /// Starts (or restarts) at 'now'.  animator<>::start wraps this and
    /// applies the start value
    void begin(time_point now)
    {
        start_ = now;
        running_ = true;
    }

    constexpr time_point started() const { return start_; }

public:
    virtual ~animator_base() = default;

    animator_base(const animator_base&) = delete;
    animator_base& operator=(const animator_base&) = delete;

    /// Starts (or restarts) at 'now'
    virtual void start(time_point now) { begin(now); }

    void stop() { running_ = false; }

    constexpr bool running() const { return running_; }

    constexpr duration length() const { return duration_; }

    constexpr loop_modes mode() const { return mode_; }

    /// Advances the animation to 'now'
    virtual void step(time_point now) = 0;
};

}
