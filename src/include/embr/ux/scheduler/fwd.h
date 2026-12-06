#pragma once

#include <cstdint>

namespace embr::ux::scheduler {

/// Timestamp handed to and from pullers, in hardware timer ticks
using time_type = std::uint64_t;

/// CRTP base of everything the scheduler pulls from.  Derived provides
/// 'void pull(time_type now)'
template <class Derived>
class puller;

}
