#pragma once

#include <cstddef>

namespace embr::dsp { inline namespace v1 {

/// Low level 2, 3 and 4 way column vector backed by a plain T[N] array,
/// so size and layout are exactly those of the array
template <class T, std::size_t N>
struct vector
{
    static_assert(N >= 2 && N <= 4, "Only 2, 3 and 4 way vectors are supported");

    using value_type = T;
    using size_type = std::size_t;

    // Public so that we remain an aggregate
    value_type values[N];

    static constexpr size_type size() { return N; }

    constexpr value_type& operator[](size_type i) { return values[i]; }
    constexpr const value_type& operator[](size_type i) const { return values[i]; }
};

}}
