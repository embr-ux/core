#pragma once

#include <cstddef>

#include "fwd.h"

namespace embr::dsp { inline namespace v1 {

/// 2D: R x C matrix backed by a plain T[R][C] array, row major
template <class T, std::size_t R, std::size_t C>
struct matrix<T, R, C>
{
    static_assert(R > 0, "matrix rows must be non zero");
    static_assert(C > 0, "matrix cols must be non zero");

    using value_type = T;
    using size_type = std::size_t;
    using row_type = value_type[C];

    // Public so that we remain an aggregate
    value_type values[R][C];

    static constexpr size_type rows() { return R; }
    static constexpr size_type cols() { return C; }

    /// Row lookup, so m[r][c] yields an element
    constexpr row_type& operator[](size_type r) { return values[r]; }
    constexpr const row_type& operator[](size_type r) const { return values[r]; }

    // Scalar compound ops, applied to every element
    // DEBT: For narrow element types like uint8_t, narrowing the promoted result
    // back down to T wraps mod 2^N rather than clamping (e.g. 200 * 2 = 400 -> 144).
    // Wrap vs clamp is undecided
    // Scalar is taken by value so it isn't reloaded per element, and so that
    // aliasing like m *= m[0][0] uses the original value throughout
    // DEBT: These walk values[0] for R * C elements, intentionally running past
    // the first row into subsequent ones.  Rows are contiguous so this is fine
    // at runtime, but it's technically UB (out of bounds of the row subarray)
    // and so these ops are not constexpr.  Relied upon for single loop codegen

    matrix& operator+=(value_type s)
    {
        value_type* p = values[0];

        for(size_type i = 0; i < R * C; ++i)
            p[i] += s;

        return *this;
    }

    matrix& operator-=(value_type s)
    {
        value_type* p = values[0];

        for(size_type i = 0; i < R * C; ++i)
            p[i] -= s;

        return *this;
    }

    matrix& operator*=(value_type s)
    {
        value_type* p = values[0];

        for(size_type i = 0; i < R * C; ++i)
            p[i] *= s;

        return *this;
    }

    matrix& operator/=(value_type s)
    {
        value_type* p = values[0];

        for(size_type i = 0; i < R * C; ++i)
            p[i] /= s;

        return *this;
    }
};

}}
