#pragma once

#include "fwd.h"
#include "concepts.h"
#include "traits.h"

#include <embr/dsp/v1/fwd.h>

#include <type_traits>
#include <utility>

namespace embr::dsp::detail { inline namespace v1 {

// DEBT: stopgap until a robust arithmetic-like trait
template <class S>
constexpr bool is_arithmetic_like_v = std::is_arithmetic_v<S> || is_fixed_point<S>::value;

/// Element wise helpers over any FixedIndexable V (see concepts.h).  rhs is
/// either an arithmetic-like scalar, applied to every element as is, or else a
/// FixedIndexable of the same size.  Tucking away here so ADL doesn't get too excited
struct ops
{
    template <class S, bool yes = true>
    using when_arithmetic = std::enable_if_t<is_arithmetic_like_v<S> == yes, int>;

    /// For free functions over two tags: same, or either void
#if __cpp_concepts
    // enable_if rather than a constrained alias, which gcc doesn't check when substituting
    template <class LhsTag, class RhsTag>
    using when_compatible_tags = std::enable_if_t<concepts::CompatibleTag<LhsTag, RhsTag>, int>;
#else
    template <class LhsTag, class RhsTag>
    using when_compatible_tags = std::enable_if_t<internal::is_compatible_tag_v<LhsTag, RhsTag>, int>;
#endif

    /// Class templates (not aliases) so a CRTP base can use them before Derived is complete
    template <class V, class RHS>
    struct operands_compatible : std::bool_constant<internal::is_compatible_tag_v<
        internal::tag_of_t<V>, internal::tag_of_t<RHS>>> {};

    /// Tagged operand wins: an untagged V with a tagged RHS yields the RHS's type
    template <class V, class RHS, class = void>
    struct rvalue_result { using type = V; };

    template <class V, class RHS>
    struct rvalue_result<V, RHS, std::enable_if_t<
        std::is_void_v<internal::tag_of_t<V>> && !std::is_void_v<internal::tag_of_t<RHS>>>>
    {
        using type = internal::remove_cvref_t<RHS>;
    };

    template <class V, class RHS>
    using rvalue_result_t = typename rvalue_result<V, RHS>::type;

    /// Scalar, or indexable with a compatible tag
    template <class V, class Arg>
    using when_operand = std::enable_if_t<operands_compatible<V, Arg>::value, int>;

    /// Indexable rhs whose tag is compatible with V's
    template <class V, class RHS>
    using when_indexable = std::enable_if_t<
        !is_arithmetic_like_v<RHS> && operands_compatible<V, RHS>::value, int>;

    // Static size(), since lhs.size() isn't constexpr before c++23 (P2280)
    template <class V>
    using indices = std::make_index_sequence<std::remove_cv_t<std::remove_reference_t<V>>::size()>;

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class Op, size_t... I>
    EMBR_DSP_INLINE_FLATTEN constexpr void static visit(
        const V& lhs,
        Op&& op,
        std::index_sequence<I...>)
    {
        (op(lhs[I]), ...);
    }

    /// Returns R, built as R{ op(...)... }, so R needs one value per element.
    /// R is V, or the tagged RHS type when it wins (see rvalue_result_t)
    template <class R, ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        when_indexable<V, RHS> = 0, size_t... I>
    constexpr R static rvalue_as(
        const V& lhs,
        const RHS& rhs,
        Op&& op,
        std::index_sequence<I...>)
    {
        return R{ op(lhs[I], rhs[I])... };
    }

    template <class R, ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0, size_t... I>
    constexpr static R rvalue_as(
        const V& lhs,
        const S rhs,
        Op&& op,
        std::index_sequence<I...>)
    {
        using traits = matrix_traits<V>;

        return R{ traits::rvalue_postprocess(op(lhs[I], rhs))... };
    }

    template <class R, ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr R rvalue_as(
        const V& lhs, RHS rhs, Op&& op)
    {
        return rvalue_as<R>(lhs, std::forward<RHS>(rhs), std::forward<Op>(op), indices<V>{});
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr V rvalue(
        const V& lhs, RHS rhs, Op&& op)
    {
        return rvalue_as<V>(lhs, std::forward<RHS>(rhs), std::forward<Op>(op));
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op,
        when_indexable<V, RHS> = 0, size_t... I>
    constexpr static void assign(
        V& lhs,
        const RHS& rhs,
        Op&& op,
        std::index_sequence<I...>)
    {
        (op(lhs[I], rhs[I]), ...);
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class S, class Op,
        when_arithmetic<S> = 0, size_t... I>
    constexpr static void assign(
        V& lhs,
        const S rhs,
        Op&& op,
        std::index_sequence<I...>)
    {
        (op(lhs[I], rhs), ...);
    }

    template <ESTD_CPP_CONCEPT(concepts::FixedIndexable) V, class RHS, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr void assign(
        V& lhs, RHS&& rhs, Op&& op)
    {
        assign(lhs, std::forward<RHS>(rhs), std::forward<Op>(op), indices<V>{});
    }
};

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...>& assign(
    matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op&& op)
{
    ops::assign(lhs, std::forward<RHS>(rhs), std::forward<Op>(op));
    return lhs;
}

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr matrix<Tag, T, dims...> rvalue(
    const matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op&& op)
{
    return ops::rvalue(lhs, std::forward<RHS>(rhs), std::forward<Op>(op));
}

template <size_t N2 = 0, class Tag, class T, size_t N, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr void visit(
    const matrix<Tag, T, N>& lhs,
    Op op)
{
    ops::visit(lhs, op, std::make_index_sequence<N2 ? N2 : N>{});
}


template <class Tag1, class Tag2, class T, size_t N, ops::when_compatible_tags<Tag1, Tag2> = 0>
constexpr bool epsilon_equal(
    const matrix<Tag1, T, N>& lhs,
    const matrix<Tag2, T, N>& rhs,
    float epsilon)
{
    for(unsigned i = 0; i < N; ++i)
    {
        const T& l = lhs[i];
        const T& r = rhs[i];

        if(l > r)
        {
            if(l - r > epsilon) return false;
        }
        else
        {
            if(r - l > epsilon) return false;
        }
    }

    return true;
}


}}  // namespace embr::dsp::detail::inline v1
