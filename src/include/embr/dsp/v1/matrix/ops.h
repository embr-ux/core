#pragma once

#include "fwd.h"
#include "concepts.h"

#include <utility>

namespace embr::dsp::detail { inline namespace v1 {

/// Element wise helpers over anything FixedIndexable (see concepts.h): a
/// matrix, or any type with operator[] and a static constexpr size().  T is the
/// scalar operand type, and Tag is carried along for the freestanding functions
/// below, which still take matrix.  The rhs of rvalue/assign is either another
/// FixedIndexable of the same size, or a scalar T applied to every element.
/// Overloads are told apart by that rhs alone, so a T which is itself
/// FixedIndexable is not supported
template <class Tag, class T>
struct ops
{
    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op, size_t... I>
    EMBR_DSP_INLINE_FLATTEN constexpr void static visit(
        const V& lhs,
        Op op,
        std::index_sequence<I...>)
    {
        static_assert(is_fixed_indexable_v<V>, "visit needs operator[] and a constexpr size()");
        static_assert(fixed_extent_v<V> >= sizeof...(I), "visit past the end of lhs");

        (op(lhs[I]), ...);
    }

    /// Returns lhs's own type, so a matrix yields a matrix and any other
    /// FixedIndexable yields itself.  Built with V{ op(lhs[I], rhs[I])... }, so
    /// V must be constructible from one value per element
    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<is_fixed_indexable_v<RHS>, int> = 0, size_t... I>
    constexpr V static rvalue(
        const V& lhs,
        const RHS& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        static_assert(is_fixed_indexable_v<V>, "rvalue needs operator[] and a constexpr size()");
        static_assert(fixed_extent_v<V> == sizeof...(I) && fixed_extent_v<RHS> == sizeof...(I),
            "rvalue operands must be the same size");

        return V{ op(lhs[I], rhs[I])... };
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<is_fixed_indexable_v<RHS>, int> = 0>
    EMBR_DSP_INLINE_FLATTEN  constexpr static V rvalue(
        const V& lhs,
        const RHS& rhs, Op op)
    {
        return rvalue(lhs, rhs, op, std::make_index_sequence<fixed_extent_v<V>>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op, size_t... I>
    constexpr static V rvalue(
        const V& lhs,
        const T rhs,
        Op op,
        std::index_sequence<I...>)
    {
        static_assert(is_fixed_indexable_v<V>, "rvalue needs operator[] and a constexpr size()");
        static_assert(fixed_extent_v<V> == sizeof...(I), "rvalue index pack must cover lhs");

        return V{ op(lhs[I], rhs)... };
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr V rvalue(
        const V& lhs, const T rhs, Op op)
    {
        return rvalue(lhs, rhs, op, std::make_index_sequence<fixed_extent_v<V>>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<is_fixed_indexable_v<RHS>, int> = 0, size_t... I>
    constexpr static V& assign(
        V& lhs,
        const RHS& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        static_assert(is_fixed_indexable_v<V>, "assign needs operator[] and a constexpr size()");
        static_assert(fixed_extent_v<V> == sizeof...(I) && fixed_extent_v<RHS> == sizeof...(I),
            "assign operands must be the same size");

        (op(lhs[I], rhs[I]), ...);
        return lhs;
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<is_fixed_indexable_v<RHS>, int> = 0>
    EMBR_DSP_INLINE_FLATTEN constexpr static V& assign(
        V& lhs,
        const RHS& rhs, Op op)
    {
        return assign(lhs, rhs, op, std::make_index_sequence<fixed_extent_v<V>>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op, size_t... I>
    constexpr static V& assign(
        V& lhs,
        const T rhs,
        Op op,
        std::index_sequence<I...>)
    {
        static_assert(is_fixed_indexable_v<V>, "assign needs operator[] and a constexpr size()");
        static_assert(fixed_extent_v<V> == sizeof...(I), "assign index pack must cover lhs");

        (op(lhs[I], rhs), ...);
        return lhs;
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr V& assign(
        V& lhs, const T rhs, Op op)
    {
        return assign(lhs, rhs, op, std::make_index_sequence<fixed_extent_v<V>>{});
    }
};

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...>& assign(
    matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<Tag, T>::assign(lhs, std::forward<RHS>(rhs), op);
}

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...> rvalue(
    const matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<Tag, T>::rvalue(lhs, std::forward<RHS>(rhs), op);
}

template <size_t N2 = 0, class Tag, class T, size_t N, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr void visit(
    const matrix<Tag, T, N>& lhs,
    Op op)
{
    ops<Tag, T>::visit(lhs, op, std::make_index_sequence<N2 ? N2 : N>{});
}


}}
