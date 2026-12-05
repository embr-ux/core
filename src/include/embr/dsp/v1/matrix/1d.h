#pragma once

#include <cstddef>

#include "fwd.h"

namespace embr::dsp { inline namespace v1 {

/// 1D: N way column vector backed by a plain T[N] array
template <class T, std::size_t N>
struct matrix<T, N>
{
    static_assert(N > 0, "matrix dims must be non zero");

    using value_type = T;
    using size_type = std::size_t;

    // Public so that we remain an aggregate
    value_type values[N];

    static constexpr size_type size() { return N; }

    constexpr value_type& operator[](size_type i) { return values[i]; }
    constexpr const value_type& operator[](size_type i) const { return values[i]; }

};

}}
