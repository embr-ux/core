#pragma once

#include "fwd.h"
#include "vector.h"

#include <cstddef>

namespace embr::ux::dsp {

/// See fwd.h for class documentation
template <class T, std::size_t R, std::size_t C>
struct matrix
{
    static_assert(R >= 2 && R <= 4, "Only 2, 3 and 4 row matrices are supported");
    static_assert(C >= 2 && C <= 4, "Only 2, 3 and 4 column matrices are supported");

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
};

/// Whole matrix multiply.  Result element type is that of T * U after usual
/// arithmetic conversion, so uint8_t * uint8_t yields int and nothing is
/// silently narrowed.  Narrowing/clamping back down is up to the caller
template <class T, class U, std::size_t R, std::size_t K, std::size_t C>
constexpr matrix<decltype(T{} * U{}), R, C> operator*(
    const matrix<T, R, K>& lhs, const matrix<U, K, C>& rhs)
{
    using value_type = decltype(T{} * U{});

    matrix<value_type, R, C> result{};

    for(std::size_t r = 0; r < R; ++r)
        for(std::size_t c = 0; c < C; ++c)
            for(std::size_t k = 0; k < K; ++k)
                result.values[r][c] += lhs.values[r][k] * rhs.values[k][c];

    return result;
}

/// Matrix * column vector.  Same element type rules as matrix * matrix
template <class T, class U, std::size_t R, std::size_t C>
constexpr vector<decltype(T{} * U{}), R> operator*(
    const matrix<T, R, C>& lhs, const vector<U, C>& rhs)
{
    using value_type = decltype(T{} * U{});

    vector<value_type, R> result{};

    for(std::size_t r = 0; r < R; ++r)
        for(std::size_t c = 0; c < C; ++c)
            result.values[r] += lhs.values[r][c] * rhs.values[c];

    return result;
}

}
