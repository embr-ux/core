#pragma once

#include "concepts.h"
#include "fwd.h"

#include <type_traits>

namespace embr::ux::scheduler {

/// Duck typed, not virtual: Derived supplies 'void pull(time_type now)' and
/// this base routes to it without any vtable cost
template <class Derived>
class puller
{
protected:
    puller() = default;

public:
    /// Call Derived::pull.  Derived defaulted so its concept is checked at the
    /// call, when Derived is complete (c++20 and up)
    template <ESTD_CPP_CONCEPT(concepts::Puller) D = Derived>
    void invoke(time_type now)
    {
        static_assert(std::is_base_of<puller<D>, D>::value,
            "Derived must inherit from puller<Derived>");

        static_cast<D&>(*this).pull(now);
    }
};

}
