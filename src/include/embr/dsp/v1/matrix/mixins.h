#pragma once

#include "fwd.h"
#include "ops.h"

#include <type_traits>
#include <utility>

namespace embr::dsp::mixins { inline namespace v1 {

template <class Derived, class T>
class assign_ops
{
    template <class Arg, class Op>
    constexpr Derived& assign(Arg&& arg, Op&& op)
    {
        Derived& d = *static_cast<Derived*>(this);
        detail::ops::assign(d, std::forward<Arg>(arg), std::forward<Op>(op));
        return d;
    }

public:
    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator<<=(Arg&& arg)
    {
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs <<= rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator>>=(Arg&& arg)
    {
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs >>= rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator*=(Arg&& arg)
    {
        // 14DEC26 MB DEBT: I think we need to consider a clamp operation here sometimes
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs *= rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator/=(Arg&& arg)
    {
        return assign(std::forward<Arg>(arg),
            [](T& lhs, const auto& rhs) { lhs /= rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(Arg&& addend)
    {
        return assign(std::forward<Arg>(addend),
            [](T& lhs, const auto& rhs) { lhs += rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator-=(Arg&& subtrahend)
    {
        return assign(std::forward<Arg>(subtrahend),
            [](T& lhs, const auto& rhs) { lhs -= rhs; });
    }
};

template <class Derived, class T>
class rvalue_ops
{
    constexpr const Derived& d() const { return *static_cast<const Derived*>(this); }

    // Converts each op result back to T, so narrow T builds without a narrowing
    // error.  rhs is generic since it's either a scalar or an rhs element
    template <class Arg, class Op>
    constexpr detail::rvalue_result_t<Derived, Arg> rvalue(Arg&& arg, Op&& op) const
    {
        using value_type = typename Derived::value_type;
        using result_type = detail::rvalue_result_t<Derived, Arg>;

        // Promoting to the tagged rhs must not narrow or widen elements
        static_assert(std::is_same_v<value_type, typename result_type::value_type>,
            "tagged rhs needs the same element type as the untagged lhs");

        return detail::ops::rvalue_as<result_type>(d(), std::forward<Arg>(arg),
            [op = std::forward<Op>(op)](const value_type& lhs, const auto& rhs)
            { return value_type(op(lhs, rhs)); });
    }

public:
    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN detail::rvalue_result_t<Derived, Arg> operator*(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs * rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN detail::rvalue_result_t<Derived, Arg> operator/(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs / rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN detail::rvalue_result_t<Derived, Arg> operator+(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs + rhs; });
    }

    template <class Arg, detail::when_operand_or_scalar<Derived, Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN detail::rvalue_result_t<Derived, Arg> operator-(Arg&& subtrahend) const
    {
        return rvalue(std::forward<Arg>(subtrahend),
            [](const T& lhs, const auto& rhs) { return lhs - rhs; });
    }
};

/// Both of the above, for a 1D matrix-like Derived
template <class Derived, class T>
struct matrix :
    assign_ops<Derived, T>,
    rvalue_ops<Derived, T>
{
};

}}  // namespace embr::dsp::mixins::inline v1
