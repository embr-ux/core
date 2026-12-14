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
    template <class T2, class Op, unsigned... I>
    constexpr matrix<T, sizeof ...(I)> static rvalue(
        const matrix<T, sizeof ...(I)>& lhs,
        const matrix<T2, sizeof ...(I)>& rhs,
        Op op,
        std::index_sequence<I...>)
    {
        return {{ op(lhs[I], rhs[I])... }};
    }

    template <class T2, unsigned N, class Op>
    EMBR_DSP_INLINE_FLATTEN  constexpr static matrix<T, N> rvalue(
        const matrix<T, N>& lhs,
        const matrix<T2, N>& rhs, Op op)
    {
        return rvalue(lhs, rhs, op, std::make_index_sequence<N>{});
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
};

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

    template <class Op>
    Derived& assign(const Derived& rhs, Op op)
    {
        return ops<typename Derived::tag, T>::assign(d(), rhs, op);
    }

public:
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(const T addend)
    {
        Derived& lhs = d();
        for(unsigned i = 0; i < N; ++i)
            lhs[i] += addend;

        return lhs;
    }

    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(const Derived& addend)
    {
        return assign(addend, [](T& lhs, const auto rhs) { lhs += rhs; });
    }

    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator-=(const Derived& subtrahend)
    {
        assign(subtrahend, [](T& lhs, const auto rhs) { lhs -= rhs; });
    }
};

template <class Derived, class T, unsigned N>
class rvalue_ops<Derived, T, N>
{
public:
};


}}  // namespace embr::dsp::mixins::inline v1
