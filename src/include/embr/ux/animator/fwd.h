#pragma once

#include <estd/chrono.h>

namespace embr::ux::animator {

namespace detail {

/// Tag only, so time_point has a Clock to name.  It has no now(): whoever
/// drives the animators supplies the time, typically by converting its own
/// clock with time_point(duration(now.time_since_epoch())).  This keeps
/// animator_base independent of any scheduler Clock
struct clock;

}

/// Microseconds, matching esp_clock and the scheduler's usual resolution
using duration = estd::chrono::duration<int64_t, estd::micro>;
using time_point = estd::chrono::time_point<detail::clock, duration>;

/// What happens once an animation reaches its end
enum class loop_modes
{
    once,       ///< Runs once, lands on the end and stops
    repeat,     ///< Starts over from the beginning
    ping_pong   ///< Turns around and runs back, and so on
};

class animator_base;

template <class Scalar = float>
class animator;

}
