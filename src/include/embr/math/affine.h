#pragma once

// Affine transforms: an N x N linear part plus an offset, which is the
// (N + 1) x (N + 1) homogeneous matrix with its constant bottom row left out.
// Applying one to a point takes N * N multiplies, where the homogeneous form
// takes (N + 1)^2.  Column vectors, so a product applies its right operand first

#include "fwd.h"
#include "vector.h"

#include <cmath>
#include <cstddef>
#include <utility>

namespace embr::math {

/// p -> linear * p + offset
template <class T, std::size_t N>
struct affine
{
    using value_type = T;

    embr::dsp::matrix<T, N, N> linear;
    vector<T, N> offset;
};

template <class T>
using affine2 = affine<T, 2>;
template <class T>
using affine3 = affine<T, 3>;

/// Transforms a point
template <class T, std::size_t N>
EMBR_MATH_INLINE_FLATTEN constexpr vector<T, N> operator*(const affine<T, N>& m, const vector<T, N>& p)
{
    return m.linear * p + m.offset;
}

/// Composes: the result applies b first, then a
template <class T, std::size_t N>
EMBR_MATH_INLINE_FLATTEN constexpr affine<T, N> operator*(const affine<T, N>& a, const affine<T, N>& b)
{
    return { a.linear * b.linear, a.linear * b.offset + a.offset };
}

template <class T, std::size_t N>
constexpr affine<T, N> translation(const vector<T, N>& offset)
{
    affine<T, N> m{};

    for(std::size_t i = 0; i < N; ++i)
        m.linear[i][i] = 1;

    m.offset = offset;

    return m;
}

namespace detail {

// One cell of the scaling's linear part: s[row] on the diagonal, 0 elsewhere
// Brace elision fills the rows, which is intentional and legal C++
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-braces"
#endif
template <class T, std::size_t N, std::size_t... K>
constexpr embr::dsp::matrix<T, N, N> scaling_linear(const vector<T, N>& s, std::index_sequence<K...>)
{
    return {{ (K / N == K % N ? s[K / N] : T(0))... }};
}
#ifdef __clang__
#pragma clang diagnostic pop
#endif

}

/// Scales axis i by s[i], with no offset
template <class T, std::size_t N>
EMBR_MATH_INLINE constexpr affine<T, N> scaling(const vector<T, N>& s)
{
    return { detail::scaling_linear(s, std::make_index_sequence<N * N>{}), {} };
}

/// Scales what m sends out on axis i by s[i], so scaled(m, s) * p is
/// scaling(s) * (m * p) without a matrix product
template <class T, std::size_t N>
EMBR_MATH_INLINE constexpr affine<T, N> scaled(affine<T, N> m, const vector<T, N>& s)
{
    for(std::size_t i = 0; i < N; ++i)
    {
        for(std::size_t j = 0; j < N; ++j)
            m.linear[i][j] *= s[i];

        m.offset[i] *= s[i];
    }

    return m;
}

namespace detail {

// Column j of m dotted with v, summed in row order
template <class T, std::size_t N, std::size_t... I>
constexpr T column_dot(const embr::dsp::matrix<T, N, N>& m, std::size_t j, const vector<T, N>& v,
    std::index_sequence<I...>)
{
    return (... + (m[I][j] * v[I]));
}

template <class T, std::size_t N, std::size_t... J>
constexpr vector<T, N> transposed_times(const embr::dsp::matrix<T, N, N>& m, const vector<T, N>& v,
    std::index_sequence<J...> j)
{
    return { column_dot(m, J, v, j)... };
}

}

/// m transposed, times v.  For a rotation the transpose is the inverse, so
/// this takes a direction from the rotated space back
template <class T, std::size_t N>
constexpr vector<T, N> inverse_rotate(const embr::dsp::matrix<T, N, N>& m, const vector<T, N>& v)
{
    return detail::transposed_times(m, v, std::make_index_sequence<N>{});
}

namespace detail {

// One cell of the plane rotation's linear part
template <std::size_t I, std::size_t J, class T>
constexpr T rotation_cell(std::size_t row, std::size_t col, T c, T s)
{
    if(row == col) return row == I || row == J ? c : T(1);
    if(row == I && col == J) return -s;
    if(row == J && col == I) return s;
    return T(0);
}

// Cell K is row K / N, column K % N, so one pack covers all N * N cells
// Brace elision fills the rows, which is intentional and legal C++
#ifdef __clang__
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmissing-braces"
#endif
template <std::size_t I, std::size_t J, std::size_t N, class T, std::size_t... K>
constexpr embr::dsp::matrix<T, N, N> rotation_linear(T c, T s, std::index_sequence<K...>)
{
    return {{ rotation_cell<I, J>(K / N, K % N, c, s)... }};
}
#ifdef __clang__
#pragma clang diagnostic pop
#endif

}

/// Rotates by angle (radians) in the plane of axes I and J, turning I toward
/// J.  The identity except for cos at (I, I) and (J, J), -sin at (I, J) and
/// sin at (J, I).  N comes first since nothing passed in names it, and the
/// plane defaults to xy, the only one in 2D
template <std::size_t N, std::size_t I = 0, std::size_t J = 1, class T>
inline affine<T, N> rotation(T angle)
{
    static_assert(I < N && J < N, "rotation: plane axes must be less than N");
    static_assert(I != J, "rotation: plane axes must differ");

    const T c = std::cos(angle), s = std::sin(angle);

    return { detail::rotation_linear<I, J, N>(c, s, std::make_index_sequence<N * N>{}), {} };
}

// 3D names for the plane rotations.  Counterclockwise by angle (radians) seen
// from the positive axis looking back at the origin

/// The yz plane
template <class T>
inline affine3<T> rotation_x(T angle)
{
    return rotation<3, 1, 2>(angle);
}

/// The zx plane, in that order so it turns z toward x
template <class T>
inline affine3<T> rotation_y(T angle)
{
    return rotation<3, 2, 0>(angle);
}

/// The xy plane
template <class T>
inline affine3<T> rotation_z(T angle)
{
    return rotation<3, 0, 1>(angle);
}

} // namespace embr::math
