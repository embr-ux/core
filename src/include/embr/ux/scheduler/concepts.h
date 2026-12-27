#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

// Duck typed contracts, real concepts under c++20 via ESTD_CPP_CONCEPT.  Under
// c++17 these are not compiled, but they still spell out what is expected:
//
//  Clock:        std style, what context tells time by
//                'rep', 'period', 'duration' and 'time_point' types
//                'static time_point now()'
//                A default constructed time_point (zero, the epoch) means
//                don't wake/asleep, so time zero is off-limits as an actual
//                time
//  Poller:       'p.poll_one(now, args...)' with 'time_point now' and
//                optional arguments forwarded from context::poll_one
//                Also a 'time_point' type, which must be the Clock's
//  Schedulable:  a Poller which also has
//                'time_point next() const'      zero when asleep
//                'bool due(time_point now) const' true when poll_one
//                                               should run now.  A pure query
//                'void consume(time_point now)' takes the due slot off the
//                                               schedule, before poll_one runs
//                'void last_run(time_point now)' after poll_one has run, stamps
//                                               or settles the run
//                wake() runs them in that order: due, consume, poll_one,
//                last_run.
//                consume coming before poll_one means a poller which reschedules
//                itself inside poll_one is not clobbered.  alarm instead keeps
//                its due time through poll_one and settles in last_run
//
// poller_base supplies do-nothing consume and last_run.  A poller declaring
// only the 'last_run() const' accessor hides the base's last_run mutator, so
// it must add 'using poller_base::last_run;' to bring it back.  The poller
// helpers
// (periodic, alarm, opportunistic) supply all but 'poll_one'

#if __cpp_concepts
#include <concepts>
#include <utility>

namespace embr::ux::scheduler { inline namespace concepts {

template <class T>
concept Clock = requires
{
    typename T::rep;
    typename T::period;
    typename T::duration;
    typename T::time_point;
    { T::now() } -> std::convertible_to<typename T::time_point>;
};

template <class T, class... Args>
concept Poller = requires(T& p, typename T::time_point now, Args&&... args)
{
    p.poll_one(now, std::forward<Args>(args)...);
};

template <class T, class... Args>
concept Schedulable = Poller<T, Args...> &&
    requires(T& p, const T& cp, typename T::time_point now)
{
    { cp.next() } -> std::convertible_to<typename T::time_point>;
    { cp.due(now) } -> std::convertible_to<bool>;
    p.consume(now);
    p.last_run(now);
};

}}
#endif
