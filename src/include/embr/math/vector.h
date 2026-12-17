#pragma once

// N way vector helpers on top of embr::dsp::matrix, whose mixins give the
// element wise operators

#include "fwd.h"
#include "../dsp/v1/matrix.h"

#include <cstddef>
#include <utility>

namespace embr::math {

struct vector_tag {};

/// Column vector, the same type embr::dsp's products take and return
template <class T, size_t ...dims>
struct vector :
    dsp::detail::matrix<vector_tag, T, dims...>,
    dsp::mixins::matrix<vector<T, dims...>, T>
{
    using base_type = dsp::detail::matrix<vector_tag, T, dims...>;
    using base_type::base_type;
};

namespace detail {

// Index packs rather than loops, so each operation compiles to the same
// straight line code as writing it out for N

// Obsolete since the mixins' + and -, kept as a clean reference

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
EMBR_MATH_INLINE_FLATTEN constexpr T dot(const vector<T, N>& a, const vector<T, N>& b)
{
    return detail::dot(a, b, std::make_index_sequence<N>{});
}

/// 2D matrix * vector, the vector stays a math::vector.  Element type as in dsp::matrix products
template <class T, class U, size_t R, size_t C>
constexpr vector<decltype(T{} * U{}), R> operator*(
    const dsp::matrix<T, R, C>& lhs, const vector<U, C>& rhs)
{
    vector<decltype(T{} * U{}), R> result{};

    for(size_t r = 0; r < R; ++r)
        for(size_t c = 0; c < C; ++c)
            result[r] += lhs.values[r][c] * rhs[c];

    return result;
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
