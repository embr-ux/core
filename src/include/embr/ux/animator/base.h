#pragma once

#include "fwd.h"

#include <cassert>

namespace embr::ux::animator {

/// Timing and lifecycle shared by every animator, whatever its Scalar.
/// Deliberately non-virtual, so it carries no vtable: start time, length,
/// loop mode and state come to 8 bytes on 32-bit targets.  Not a poller
/// either; whoever owns an animator polls it from its own poll_one(now)
class animator_base
{
protected:
    /// Lifecycle, which poll_one() reports on when not running
    enum class states : uint8_t
    {
        idle,       ///< Never started, or stopped
        running,
        finished    ///< A once animation which reached its end
    };

private:
    time_point start_{};
    duration duration_;
    loop_modes mode_;
    states state_ = states::idle;

protected:
    /// @param duration time for one pass from start to end.  Must not be zero
    animator_base(duration duration, loop_modes mode = loop_modes::once) :
        duration_(duration),
        mode_(mode)
    {
        assert(duration > duration::zero());
    }

    /// Protected and non-virtual: an animator_base is never destroyed
    /// through a base pointer
    ~animator_base() = default;

    constexpr time_point started() const { return start_; }

    constexpr states state() const { return state_; }

    /// Marks a once animation as having reached its end
    void finish() { state_ = states::finished; }

public:
    animator_base(const animator_base&) = delete;
    animator_base& operator=(const animator_base&) = delete;

    /// Starts, or restarts, the animation at 'now'
    void start(time_point now)
    {
        start_ = now;
        state_ = states::running;
    }

    /// Stops the animation.  It reads as not yet started until restarted
    void stop() { state_ = states::idle; }

    constexpr bool running() const { return state_ == states::running; }

    constexpr duration length() const { return duration_; }

    constexpr loop_modes mode() const { return mode_; }
};

}
