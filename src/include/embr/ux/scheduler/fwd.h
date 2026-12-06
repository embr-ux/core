#pragma once

#include <estd/chrono.h>

#include <cstdint>

namespace embr::ux::scheduler {

/// Microsecond clock tag behind time_type.  It is only a tag, the platform
/// context supplies the actual reading in now()
// NOTE: Signed because estd's duration arithmetic does not handle unsigned
// 64 bit reps
struct timer_clock
{
    using duration = estd::chrono::duration<std::int64_t, estd::micro>;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = estd::chrono::time_point<timer_clock, duration>;

    static constexpr bool is_steady = true;
};

/// Timestamp handed to and from pollers.  Zero (the epoch) means don't
/// wake/asleep, so time zero is off-limits as an actual time
// DEBT: Wraparound is not handled
using time_type = timer_clock::time_point;

/// Span between timestamps
using duration_type = timer_clock::duration;

/// Tag base every poller inherits.  A poller supplies 'void poll(time_type now)',
/// see concepts.h for the full contract
struct poller_base;

/// Polls repeatedly at a fixed period
class periodic;

/// Polls once at a scheduled time
class one_shot;

/// Polls on every wake, whatever the cause
class opportunistic;

/// How precisely a wake is timed
enum class granularity
{
    fine,   ///< Hardware timer alarm armed for the exact next timestamp
    coarse  ///< Unused for now.  Reserved, see divergence note in context::elect
};

}
