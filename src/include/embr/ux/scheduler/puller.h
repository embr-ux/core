#pragma once

#include "concepts.h"
#include "fwd.h"

#include <type_traits>

namespace embr::ux::scheduler {

/// Tag base every puller inherits, backing up the concepts with an is_base_of
/// check under c++17
struct puller_base {};

/// Gives 'p' its chance to run: pulls if due, then lets it know it ran
template <ESTD_CPP_CONCEPT(concepts::Schedulable) P>
void wake(P& p, time_type now)
{
    static_assert(std::is_base_of<puller_base, P>::value,
        "pullers must inherit from puller_base");

    if(!p.due(now)) return;

    p.pull(now);
    p.ran(now);
}

}
