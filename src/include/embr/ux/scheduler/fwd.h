#pragma once

namespace embr::ux::scheduler {

/// Base every poller inherits, supplying do-nothing consume and last_run.
/// A poller supplies
/// 'void poll(time_point now)', see concepts.h for the full contract
struct poller_base;

/// Polls repeatedly at a fixed period.  Pollers are templated on the Clock
/// they tell time by, which is the Clock their context runs on
template <class Clock>
class periodic;

/// Polls once at a scheduled time
template <class Clock>
class one_shot;

/// Polls on every wake, whatever the cause
template <class Clock>
class opportunistic;

/// How precisely a wake is timed
enum class granularity
{
    fine,   ///< Hardware timer alarm armed for the exact next timestamp
    coarse  ///< Unused for now.  Reserved, see divergence note in context::elected
};

}
