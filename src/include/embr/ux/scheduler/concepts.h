#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

#if __cpp_concepts
namespace embr::ux::scheduler { inline namespace concepts {

/// Duck typed requirements of a puller: just a 'pull' that takes the current time
template <class T>
concept Puller = requires(T& t, time_type now)
{
    t.pull(now);
};

}}
#endif
