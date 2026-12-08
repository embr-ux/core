#pragma once

#include <estd/chrono.h>

namespace embr::ux::animator {

namespace detail {

/// Tag only, so time_point has a Clock to name.  It has no now(): whoever
/// drives the animators supplies the time, typically by converting its own
/// clock with time_point(time_point::duration(now.time_since_epoch())).  This keeps
/// animator_base independent of any scheduler Clock
struct clock;

}

/// Length of one animation pass.  Kept small since there may be many
/// animators; 16-bit milliseconds caps a pass at about 65 seconds
using duration = estd::chrono::duration<uint16_t, estd::milli>;

/// Microseconds, matching esp_clock and the scheduler's usual resolution.
/// Wide, so it doesn't roll over
using time_point = estd::chrono::time_point<detail::clock,
    estd::chrono::duration<int64_t, estd::micro>>;

/// What happens once an animation reaches its end
enum class loop_modes : uint8_t
{
    once,       ///< Runs once, lands on the end and stops
    repeat,     ///< Starts over from the beginning
    ping_pong   ///< Turns around and runs back, and so on
};

class animator_base;

template <class Scalar = float>
class animator;

}
