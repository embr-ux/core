#pragma once

#include "concepts.h"
#include "fwd.h"

#include <type_traits>
#include <utility>

namespace embr::ux::scheduler {

/// Base every poller inherits.  Supplies do-nothing consume and last_run,
/// which a poller hides with its own when it has something to do.  The
/// is_base_of check in wake() guarantees every poller has these defaults
struct poller_base
{
    /// Before poll_one: takes the due slot off the schedule
    template <class TimePoint>
    void consume(TimePoint) {}

    /// After poll_one: stamps or settles the run
    template <class TimePoint>
    void last_run(TimePoint) {}
};

/// Gives 'p' its chance to run: if due, consumes the due slot, polls, then
/// stamps its last run
template <class P, class... Args>
#if __cpp_concepts
    requires concepts::Schedulable<P, Args...>
#endif
void wake(P& p, typename P::time_point now, Args&&... args)
{
    static_assert(std::is_base_of<poller_base, P>::value,
        "pollers must inherit from poller_base");

    if(!p.due(now)) return;

    p.consume(now);
    p.poll_one(now, std::forward<Args>(args)...);
    p.last_run(now);
}

}
