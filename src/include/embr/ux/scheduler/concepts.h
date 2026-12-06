#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

// Duck typed contracts, real concepts under c++20 via ESTD_CPP_CONCEPT.  Under
// c++17 these are not compiled, but they still spell out what is expected:
//
//  Poller:       'p.poll(now)' with 'time_type now'
//  Schedulable:  a Poller which also has
//                'time_type next() const'  zero when asleep
//                'bool due(time_type now)' true when poll should run now
//                'void ran(time_type now)' after poll has run
//
// The poller helpers (periodic, one_shot, opportunistic) supply all but 'poll'
//
//  Timer:        what context runs on
//                'time_type now() const'
//                'void arm(time_type next)'  zero disarms

#if __cpp_concepts
#include <concepts>

namespace embr::ux::scheduler { inline namespace concepts {

template <class T>
concept Poller = requires(T& p, time_type now)
{
    p.poll(now);
};

template <class T>
concept Schedulable = Poller<T> && requires(T& p, const T& cp, time_type now)
{
    { cp.next() } -> std::convertible_to<time_type>;
    { p.due(now) } -> std::convertible_to<bool>;
    p.ran(now);
};

template <class T>
concept Timer = requires(T& t, const T& ct, time_type next)
{
    { ct.now() } -> std::convertible_to<time_type>;
    t.arm(next);
};

}}
#endif
