#pragma once

#include <cstdint>

namespace embr::ux::scheduler {

/// Timestamp handed to and from pollers, in hardware timer ticks.
/// Zero means don't wake/asleep, so time zero is off-limits as an actual time
// DEBT: Wraparound is not handled
using time_type = std::uint64_t;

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
