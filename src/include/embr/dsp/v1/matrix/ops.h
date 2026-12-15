#pragma once

#include "fwd.h"
#include "concepts.h"

#include <type_traits>
#include <utility>

namespace embr::dsp::detail { inline namespace v1 {

/// Element wise helpers over any FixedIndexable V (see concepts.h).  rhs is
/// either an arithmetic scalar, converted to T and applied to every element, or
/// a non arithmetic FixedIndexable of the same size
template <class T>
struct ops
{
    template <class S, bool yes = true>
    using when_arithmetic = std::enable_if_t<std::is_arithmetic_v<S> == yes, int>;

    template <class S>
    using when_indexable = when_arithmetic<S, false>;

    // One index per element of V, from its static size()
    // Not lhs.size(): before c++23 (P2280) a reference parameter can't be used
    // in a constant expression, even to call a static size()
    template <class V>
    using indices = std::make_index_sequence<std::remove_cv_t<std::remove_reference_t<V>>::size()>;

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op, size_t... I>
    EMBR_DSP_INLINE_FLATTEN constexpr void static visit(
        const V& lhs,
        Op op,
        std::index_sequence<I...>)
    {
        (op(lhs[I]), ...);
    }

    /// Returns V, built as V{ op(...)... }, so V needs one value per element
    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        when_indexable<RHS> = 0, size_t... I>
    constexpr V static rvalue(
        const V& lhs,
        const RHS& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        return V{ op(lhs[I], rhs[I])... };
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<!std::is_arithmetic_v<RHS>, int> = 0>
    EMBR_DSP_INLINE_FLATTEN  constexpr static V rvalue(
        const V& lhs,
        const RHS& rhs, Op op)
    {
        return rvalue(lhs, rhs, op, indices<V>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0, size_t... I>
    constexpr static V rvalue(
        const V& lhs,
        const S rhs,
        Op op,
        std::index_sequence<I...>)
    {
        const T s = T(rhs);
        return V{ op(lhs[I], s)... };
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0>
    EMBR_DSP_INLINE_FLATTEN static constexpr V rvalue(
        const V& lhs, const S rhs, Op op)
    {
        return rvalue(lhs, rhs, op, indices<V>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<!std::is_arithmetic_v<RHS>, int> = 0, size_t... I>
    constexpr static V& assign(
        V& lhs,
        const RHS& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        (op(lhs[I], rhs[I]), ...);
        return lhs;
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        std::enable_if_t<!std::is_arithmetic_v<RHS>, int> = 0>
    EMBR_DSP_INLINE_FLATTEN constexpr static V& assign(
        V& lhs,
        const RHS& rhs, Op op)
    {
        return assign(lhs, rhs, op, indices<V>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0, size_t... I>
    constexpr static V& assign(
        V& lhs,
        const S rhs,
        Op op,
        std::index_sequence<I...>)
    {
        const T s = T(rhs);
        (op(lhs[I], s), ...);
        return lhs;
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0>
    EMBR_DSP_INLINE_FLATTEN static constexpr V& assign(
        V& lhs, const S rhs, Op op)
    {
        return assign(lhs, rhs, op, indices<V>{});
    }
};

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...>& assign(
    matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<T>::assign(lhs, std::forward<RHS>(rhs), op);
}

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...> rvalue(
    const matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<T>::rvalue(lhs, std::forward<RHS>(rhs), op);
}

template <size_t N2 = 0, class Tag, class T, size_t N, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr void visit(
    const matrix<Tag, T, N>& lhs,
    Op op)
{
    ops<T>::visit(lhs, op, std::make_index_sequence<N2 ? N2 : N>{});
}


}}
