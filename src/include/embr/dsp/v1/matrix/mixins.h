#pragma once

#include "fwd.h"
#include "ops.h"

#include <utility>

namespace embr::dsp::mixins { inline namespace v1 {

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

    template <class Arg, class Op>
    constexpr Derived& assign(Arg&& arg, Op op)
    {
        Derived& d = *static_cast<Derived*>(this);
        detail::ops<T>::assign(d, std::forward<Arg>(arg), op);
        return d;
    }

public:
    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator*=(Arg&& arg)
    {
        // 14DEC26 MB DEBT: I think we need to consider a clamp operation here sometimes
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs *= rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator/=(Arg&& arg)
    {
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs /= rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(Arg&& addend)
    {
        return assign(std::forward<Arg>(addend),
            [](T& lhs, const auto& rhs) { lhs += rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator-=(Arg&& subtrahend)
    {
        return assign(std::forward<Arg>(subtrahend),
            [](T& lhs, const auto& rhs) { lhs -= rhs; });
    }
};

template <class Derived, class T, unsigned N>
class rvalue_ops<Derived, T, N>
{
    constexpr Derived& d() { return *static_cast<Derived*>(this); }
    constexpr Derived& d() const { return *static_cast<const Derived*>(this); }

    template <class Arg, class Op>
    constexpr Derived rvalue(Arg&& arg, Op op)
    {
        return detail::ops<T>::rvalue(d(), std::forward<Arg>(arg), op);
    }

public:
    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator*(Arg&& addend)
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs * rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator/(Arg&& addend)
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs / rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator+(Arg&& addend)
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs + rhs; });
    }

    template <class Arg>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived operator-(Arg&& subtrahend)
    {
        return rvalue(std::forward<Arg>(subtrahend),
            [](const T& lhs, const auto& rhs) { return lhs - rhs; });
    }
};


}}  // namespace embr::dsp::mixins::inline v1
