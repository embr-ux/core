#pragma once

#include <estd/chrono.h>

namespace embr::ux::animator {

namespace detail {

/// Tag only, so time_point has a Clock to name.  It has no now(): whoever
/// drives the animators supplies the time, typically by converting its own
/// clock with time_point(duration_cast<time_point::duration>(
/// now.time_since_epoch())).  This keeps animator_base independent of any
/// scheduler Clock
struct clock;

}

/// Length of one animation pass.  Kept small since there may be many
/// animators; 16-bit milliseconds caps a pass at about 65 seconds
using duration = estd::chrono::duration<uint16_t, estd::milli>;

/// 32-bit milliseconds, kept small like duration.  Wraps after about 49.7
/// days, which is harmless: animators only ever take the difference of two
/// time points, never compare them
using time_point = estd::chrono::time_point<detail::clock,
    estd::chrono::duration<uint32_t, estd::milli>>;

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

template <class Scalar = float>
class linear;

template <class Scalar = float>
class in;

template <class Scalar = float>
class out;

template <class Scalar = float>
class in_out;

}
