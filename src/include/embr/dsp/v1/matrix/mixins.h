#pragma once

#include "fwd.h"

#include <utility>

namespace embr::dsp::mixins { inline namespace v1 {

template <class Tag, class T>
struct ops
{
    template <class T2, size_t N>
    using matrix = detail::matrix<Tag, T2, N>;

    // to put add/subtract down here at matrix level
    // CRTP/mixins are not great because aggregate initialization gets borked, and we'd like to keep that
    template <class T2, class Op, size_t... I>
    constexpr matrix<T, sizeof ...(I)> static rvalue(
        const matrix<T, sizeof ...(I)>& lhs,
        const matrix<T2, sizeof ...(I)>& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        return matrix<T, sizeof ...(I)>{ op(lhs[I], rhs[I])... };
    }

    template <class T2, size_t N, class Op>
    EMBR_DSP_INLINE_FLATTEN  constexpr static matrix<T, N> rvalue(
        const matrix<T, N>& lhs,
        const matrix<T2, N>& rhs, Op op)
    {
        return rvalue(lhs, rhs, op, std::make_index_sequence<N>{});
    }

    template <size_t N, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr matrix<T, N> rvalue(
        const matrix<T, N>& lhs, const T rhs, Op op)
    {
        matrix<T, N> temp;
        // DEBT: Do parameter pack version here too
        for(unsigned i = 0; i < N; ++i) temp = op(lhs[i], rhs);

        return temp;
    }

    template <class T2, class Op, size_t... I>
    constexpr static matrix<T, sizeof...(I)>& assign(
        matrix<T, sizeof...(I)>& lhs,
        const matrix<T2, sizeof...(I)>& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        (op(lhs[I], rhs[I]), ...);
        return lhs;
    }

    template <class T2, size_t N, class Op>
    EMBR_DSP_INLINE_FLATTEN constexpr static matrix<T, N>& assign(
        matrix<T, N>& lhs,
        const matrix<T2, N>& rhs, Op op)
    {
        return assign(lhs, rhs, op, std::make_index_sequence<N>{});
    }

    template <size_t N, class Op>
    EMBR_DSP_INLINE_FLATTEN static constexpr matrix<T, N>& assign(
        matrix<T, N>& lhs, const T rhs, Op op)
    {
        // DEBT: Do parameter pack version here too
        for(unsigned i = 0; i < N; ++i) op(lhs[i], rhs);

        return lhs;
    }
};

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr detail::matrix<Tag, T, dims...>& assign(
    detail::matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<Tag, T>::assign(lhs, std::forward<RHS>(rhs), op);
}

template <class Tag, class T, class RHS, class Op, size_t... dims>
EMBR_DSP_INLINE_FLATTEN constexpr detail::matrix<Tag, T, dims...> rvalue(
    const detail::matrix<Tag, T, dims...>& lhs, RHS&& rhs, Op op)
{
    return ops<Tag, T>::rvalue(lhs, std::forward<RHS>(rhs), op);
}

template <class Derived, class T, unsigned... dims>
class assign_ops
{
    static_assert(sizeof ...(dims) > 0);
};

template <class Derived, class T, unsigned... dims>
class rvalue_ops
{
    static_assert(sizeof ...(dims) > 0);
};

template <class Derived, class T, unsigned N>
class assign_ops<Derived, T, N>
{
    constexpr Derived& d() { return *static_cast<Derived*>(this); }
    constexpr Derived& d() const { return *static_cast<const Derived*>(this); }

public:
    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator*=(Arg&& addend)
    {
        // 14DEC26 MB DEBT: I think we need to consider a clamp operation here sometimes
        return assign(d(), std::forward<Arg>(addend),
            [](T& lhs, const auto& rhs) { lhs *= rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator/=(Arg&& addend)
    {
        return assign(d(), std::forward<Arg>(addend),
            [](T& lhs, const auto& rhs) { lhs /= rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(Arg&& addend)
    {
        return assign(d(), std::forward<Arg>(addend),
            [](T& lhs, const auto& rhs) { lhs += rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator-=(Arg&& subtrahend)
    {
        return assign(d(), std::forward<Arg>(subtrahend),
            [](T& lhs, const auto& rhs) { lhs -= rhs; });
    }
};

template <class Derived, class T, unsigned N>
class rvalue_ops<Derived, T, N>
{
    constexpr Derived& d() { return *static_cast<Derived*>(this); }
    constexpr Derived& d() const { return *static_cast<const Derived*>(this); }

public:
    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator*(Arg&& addend)
    {
        return rvalue(d(), std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs * rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator+(Arg&& addend)
    {
        return rvalue(d(), std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs + rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator-(Arg&& subtrahend)
    {
        return rvalue(d(), std::forward<Arg>(subtrahend),
            [](const T& lhs, const auto& rhs) { return lhs - rhs; });
    }
};


}}  // namespace embr::dsp::mixins::inline v1
