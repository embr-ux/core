#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

#if __cpp_concepts
#include <concepts>

namespace embr::ux::scheduler { inline namespace concepts {

/// Duck typed requirements of a puller: just a 'pull' that takes the current time
template <class T>
concept Puller = requires(T& t, time_type now)
{
    t.pull(now);
};

/// What a context needs from each puller: the puller helpers (periodic,
/// one_shot, opportunistic) all satisfy this
template <class T>
concept Schedulable = Puller<T> && requires(T& t, const T& ct, time_type now)
{
    { ct.next() } -> std::convertible_to<time_type>;
    t.wake(now);
};

}}
#endif
