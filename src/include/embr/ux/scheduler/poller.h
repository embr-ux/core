#pragma once

#include "concepts.h"
#include "fwd.h"

#include <type_traits>

namespace embr::ux::scheduler {

/// Tag base every poller inherits, backing up the concepts with an is_base_of
/// check under c++17
struct poller_base {};

/// Gives 'p' its chance to run: if due, consumes the due slot, polls, then
/// lets it know it ran
template <ESTD_CPP_CONCEPT(concepts::Schedulable) P>
void wake(P& p, typename P::time_point now)
{
    static_assert(std::is_base_of<poller_base, P>::value,
        "pollers must inherit from poller_base");

    if(!p.due(now)) return;

    p.consume(now);
    p.poll(now);
    p.ran(now);
}

}
