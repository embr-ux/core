#pragma once

// N way vector helpers on top of embr::dsp::matrix, which has the
// container and the products but no element wise or vector operations

#include "fwd.h"
#include "../dsp/v1/matrix.h"

#include <cstddef>
#include <utility>

namespace embr::math {

/// Column vector, the same type embr::dsp's products take and return
template <class T, std::size_t N>
using vector = embr::dsp::matrix<T, N>;

namespace detail {

// Index packs rather than loops, so each operation compiles to the same
// straight line code as writing it out for N

template <class T, std::size_t N, std::size_t... I>
EMBR_MATH_INLINE constexpr vector<T, N> add(const vector<T, N>& a, const vector<T, N>& b, std::index_sequence<I...>)
{
    return vector<T, N>{ (a[I] + b[I])... };
}

template <class T, std::size_t N, std::size_t... I>
EMBR_MATH_INLINE constexpr vector<T, N> subtract(const vector<T, N>& a, const vector<T, N>& b, std::index_sequence<I...>)
{
    return vector<T, N>{ (a[I] - b[I])... };
}

// A left fold, so the sum runs in index order
template <class T, std::size_t N, std::size_t... I>
EMBR_MATH_INLINE constexpr T dot(const vector<T, N>& a, const vector<T, N>& b, std::index_sequence<I...>)
{
    return (... + (a[I] * b[I]));
}

}

template <class T, std::size_t N>
EMBR_MATH_INLINE_FLATTEN constexpr vector<T, N> operator+(const vector<T, N>& a, const vector<T, N>& b)
{
    return detail::add(a, b, std::make_index_sequence<N>{});
}

template <class T, std::size_t N>
EMBR_MATH_INLINE_FLATTEN constexpr vector<T, N> operator-(const vector<T, N>& a, const vector<T, N>& b)
{
    return detail::subtract(a, b, std::make_index_sequence<N>{});
}

template <class T, std::size_t N>
EMBR_MATH_INLINE_FLATTEN constexpr T dot(const vector<T, N>& a, const vector<T, N>& b)
{
    return detail::dot(a, b, std::make_index_sequence<N>{});
}

/// 3D only
template <class T>
EMBR_MATH_INLINE constexpr vector<T, 3> cross(const vector<T, 3>& a, const vector<T, 3>& b)
{
    return vector<T, 3>{
        a[1] * b[2] - a[2] * b[1],
        a[2] * b[0] - a[0] * b[2],
        a[0] * b[1] - a[1] * b[0] };
}

}
