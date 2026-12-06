#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

// Duck typed contracts, real concepts under c++20 via ESTD_CPP_CONCEPT.  Under
// c++17 these are not compiled, but they still spell out what is expected:
//
//  Puller:       'p.pull(now)' with 'time_type now'
//  Schedulable:  a Puller which also has
//                'time_type next() const'  zero when asleep
//                'bool due(time_type now)' true when pull should run now
//                'void ran(time_type now)' after pull has run
//
// The puller helpers (periodic, one_shot, opportunistic) supply all but 'pull'

#if __cpp_concepts
#include <concepts>

namespace embr::ux::scheduler { inline namespace concepts {

template <class T>
concept Puller = requires(T& p, time_type now)
{
    p.pull(now);
};

template <class T>
concept Schedulable = Puller<T> && requires(T& p, const T& cp, time_type now)
{
    { cp.next() } -> std::convertible_to<time_type>;
    { p.due(now) } -> std::convertible_to<bool>;
    p.ran(now);
};

}}
#endif
