#pragma once

#include "fwd.h"

#include <cstddef>
#include <utility>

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

    // Scalar compound ops, applied to every element
    // DEBT: For narrow element types like uint8_t, narrowing the promoted result
    // back down to T wraps mod 2^N rather than clamping (e.g. 200 * 2 = 400 -> 144).
    // Wrap vs clamp is undecided
    // Scalar is taken by value so it isn't reloaded per element, and so that
    // aliasing like v *= v[0] uses the original value throughout

    constexpr matrix& operator+=(value_type s)
    {
        for(size_type i = 0; i < N; ++i)
            values[i] += s;

        return *this;
    }

    constexpr matrix& operator-=(value_type s)
    {
        for(size_type i = 0; i < N; ++i)
            values[i] -= s;

        return *this;
    }

    constexpr matrix& operator*=(value_type s)
    {
        for(size_type i = 0; i < N; ++i)
            values[i] *= s;

        return *this;
    }

    constexpr matrix& operator/=(value_type s)
    {
        for(size_type i = 0; i < N; ++i)
            values[i] /= s;

        return *this;
    }

private:
    // EXPERIMENTAL
    // to put add/subtract down here at matrix level
    // CRTP/mixins are not great because aggregate initialization gets borked, and we'd like to keep that
    template <class T2, class Op, size_type... I>
    constexpr matrix op_impl(
        const matrix<T2, N>& rhs,
        Op op,
        std::index_sequence<I...>) const
    {
        return {{ op(values[I], rhs[I])... }};
    }

    template <class T2, class Op>
    EMBR_DSP_INLINE_FLATTEN  constexpr matrix op_impl(const matrix<T2, N>& rhs, Op op) const
    {
        return op_impl(rhs, op, std::make_index_sequence<N>{});
    }

    template <class T2, class Op, size_type... I>
    constexpr matrix& op_assign_impl(
        const matrix<T2, N>& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        (op(values[I], rhs[I]), ...);
        return *this;
    }

    template <class T2, class Op>
    EMBR_DSP_INLINE_FLATTEN constexpr matrix& op_assign_impl(const matrix<T2, N>& rhs, Op op)
    {
        return op_assign_impl(rhs, op, std::make_index_sequence<N>{});
    }

public:
/*
    template <class T2>
    EMBR_DSP_INLINE_FLATTEN constexpr matrix operator-=(const matrix<T2, N>& subtrahend)
    {
        return op_assign_impl(subtrahend, [](T lhs, T2 rhs) { return lhs - rhs; });
    }

    template <class T2>
    EMBR_DSP_INLINE_FLATTEN constexpr matrix operator-(const matrix<T2, N>& subtrahend) const
    {
        return op_impl(subtrahend, [](T lhs, T2 rhs) { return lhs - rhs; });
    }   */
};

}}
