#pragma once

#include <cstddef>

namespace embr::dsp { inline namespace v1 {

/// Low level matrix backed by a plain T array of the given dims, so size and
/// layout are exactly those of the array.  Only 1D and 2D are specialized;
/// 3D and beyond are an exercise left to the reader
template <class T, std::size_t... dims>
struct matrix;

/// 1D: 2, 3 or 4 way column vector backed by a plain T[N] array
template <class T, std::size_t N>
struct matrix<T, N>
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

/// 2D: R x C (2..4 each) matrix backed by a plain T[R][C] array, row major
template <class T, std::size_t R, std::size_t C>
struct matrix<T, R, C>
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
// DEBT: For narrow element types like uint8_t, narrowing the promoted result
// back down to T wraps mod 2^N rather than clamping (e.g. 200 * 2 = 400 -> 144).
// Wrap vs clamp is undecided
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

/// 2D matrix * 1D column vector.  Same element type rules as 2D * 2D
// DEBT: For narrow element types like uint8_t, narrowing the promoted result
// back down to T wraps mod 2^N rather than clamping (e.g. 200 * 2 = 400 -> 144).
// Wrap vs clamp is undecided
template <class T, class U, std::size_t R, std::size_t C>
constexpr matrix<decltype(T{} * U{}), R> operator*(
    const matrix<T, R, C>& lhs, const matrix<U, C>& rhs)
{
    using value_type = decltype(T{} * U{});

    matrix<value_type, R> result{};

    for(std::size_t r = 0; r < R; ++r)
        for(std::size_t c = 0; c < C; ++c)
            result.values[r] += lhs.values[r][c] * rhs.values[c];

    return result;
}

}}
