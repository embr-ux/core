#pragma once

#include <estd/chrono.h>

namespace embr::ux::animator {

/// Microsecond clock the animator tells time by.  Deliberately not tied to
/// any scheduler Clock, so one list of animator_base works whichever Clock
/// the loop runs on.  Convert a scheduler time_point with
/// time_point(duration(now.time_since_epoch()))
struct clock
{
    using rep = int64_t;
    using period = estd::micro;
    using duration = estd::chrono::duration<rep, period>;
    using time_point = estd::chrono::time_point<clock, duration>;

    static constexpr bool is_steady = true;
};

using duration = clock::duration;
using time_point = clock::time_point;

/// What happens once an animation reaches its end
enum class loop_mode
{
    once,       ///< Runs once, lands on the end and stops
    repeat,     ///< Starts over from the beginning
    ping_pong   ///< Turns around and runs back, and so on
};

class animator_base;

template <class Scalar = float>
class animator;

}
