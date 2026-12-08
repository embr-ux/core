#pragma once

#include <estd/chrono.h>

namespace embr::ux::animator {

/// Length of one animation pass.  Kept small since there may be many
/// animators; 16-bit milliseconds caps a pass at about 65 seconds
using duration = estd::chrono::duration<uint16_t, estd::milli>;

/// What happens once an animation reaches its end
enum class loop_modes : uint8_t
{
    once,       ///< Runs once, lands on the end and stops
    repeat,     ///< Starts over from the beginning
    ping_pong   ///< Turns around and runs back, and so on
};

template <class TimePoint>
class animator_base;

template <class TimePoint, class Scalar = float>
class animator;

template <class TimePoint, class Scalar = float>
class linear;

template <class TimePoint, class Scalar = float>
class in;

template <class TimePoint, class Scalar = float>
class out;

template <class TimePoint, class Scalar = float>
class in_out;

}
