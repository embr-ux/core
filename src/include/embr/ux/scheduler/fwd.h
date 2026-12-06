#pragma once

#include <cstdint>

namespace embr::ux::scheduler {

/// Timestamp handed to and from pullers, in hardware timer ticks.
/// Zero means don't wake/asleep, so time zero is off-limits as an actual time
// DEBT: Wraparound is not handled
using time_type = std::uint64_t;

/// CRTP base of everything the scheduler pulls from.  Derived provides
/// 'void pull(time_type now)'
template <class Derived>
class puller;

/// Pulls repeatedly at a fixed period
template <class Derived>
class periodic;

/// Pulls once at a scheduled time
template <class Derived>
class one_shot;

/// Pulls on every wake, whatever the cause
template <class Derived>
class opportunistic;

/// How precisely a wake is timed
enum class granularity
{
    fine,   ///< Hardware timer alarm armed for the exact next timestamp
    coarse  ///< Unused for now.  Reserved, see divergence note in context::elect
};

}
