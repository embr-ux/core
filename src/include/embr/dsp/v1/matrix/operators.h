#pragma once

#include "1d.h"
#include "2d.h"
#include "ops.h"

#include <cstddef>
#include <iosfwd>

namespace embr::dsp { inline namespace v1 {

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
            // NOTE: '#pragma GCC unroll N' on this loop measurably helped 4x4 and
            // larger on esp32/ARM/RISC-V.  Not applied since large 2D matrices
            // aren't anticipated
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

namespace embr::dsp::detail { inline namespace v1 {

template <class Tag1, class Tag2, class T1, class T2, size_t N,
    internal::when_compatible_tags<Tag1, Tag2> = 0>
constexpr bool operator==(
    const matrix<Tag1, T1, N>& lhs,
    const matrix<Tag2, T2, N>& rhs)
{
    for(size_t i = 0; i < N; ++i)
        if(lhs[i] != rhs[i])    return false;

    return true;
}

template <class Tag1, class Tag2, class T1, class T2, size_t N,
    internal::when_compatible_tags<Tag1, Tag2> = 0>
constexpr bool operator!=(
    const matrix<Tag1, T1, N>& lhs, const matrix<Tag2, T2, N>& rhs)
{
    for(size_t i = 0; i < N; ++i)
        if(lhs[i] == rhs[i])
            continue;
        else
            return true;

    return false;
}

template <class Char, class Tag, class T, size_t N>
std::basic_ostream<Char>& operator<<(std::basic_ostream<Char>& out, const matrix<Tag, T, N>& m)
{
    // Bring int8_t/uint8_t/unsigned char up to an integer so it renders as such and
    // not a character
    using upcast = std::conditional_t<sizeof(T) == 1, int, T>;

    visit<N - 1>(m, [&](const T& v) { out << upcast(v) << ", "; });

    out << upcast(m[N - 1]);

    return out;
}

}}

