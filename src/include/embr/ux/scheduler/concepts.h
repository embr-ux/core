#pragma once

#include <estd/internal/macros.h>

//  Clock:        std style, what context tells time by
//                'rep', 'period', 'duration' and 'time_point' types
//                'static time_point now()'
//                A default constructed time_point (zero, the epoch) means
//                don't wake/asleep, so time zero is off-limits as an actual
//                time
//  Poller:       'p.poll_one(now)' with 'time_point now'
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

template <class T>
concept Poller = requires(T& p, typename T::time_point now)
{
    // 27DEC26 MB DEBT: No graceful way to do variadic arguments, but at least
    // we can detect the presence of SOMETHING named poll_one
    //p.poll_one(now);
    &T::poll_one;
};

template <class T>
concept Schedulable = Poller<T> &&
    requires(T& p, const T& cp, typename T::time_point now)
{
    { cp.next() } -> std::convertible_to<typename T::time_point>;
    { cp.due(now) } -> std::convertible_to<bool>;
    p.consume(now);
    p.last_run(now);
};

}}
#endif
