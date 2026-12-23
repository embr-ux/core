#pragma once

#include "fwd.h"
#include "ops.h"
#include "traits.h"

#include <type_traits>
#include <utility>

namespace embr::dsp::mixins { inline namespace v1 {

// Deviating mixin behavior based on tag
// EXPERIMENTAL - ultimately traits really is the decider so we'll see how
// clunky (or not) it is to do the actual execution in the mixin
struct clamped_mode_tag {};

template <class Derived, class Variant = void>
class assign_ops
{
    template <class Arg>
    using when_operand = detail::ops::when_operand<Derived, Arg>;

    template <class Arg, class Op>
    constexpr Derived& assign(Arg&& arg, Op&& op)
    {
        Derived& d = *static_cast<Derived*>(this);
        detail::ops::assign(d, std::forward<Arg>(arg), std::forward<Op>(op));
        return d;
    }

    template <class D = Derived>
    using V = typename detail::matrix_traits<D>::value_type;

public:
    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator<<=(Arg&& arg)
    {
        using reference = V<Derived>&;

        return assign(std::forward<Arg>(arg),
            [](reference lhs, const auto& rhs) { lhs <<= rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator>>=(Arg&& arg)
    {
        using reference = V<Derived>&;

        return assign(std::forward<Arg>(arg),
            [](reference lhs, const auto& rhs) { lhs >>= rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator*=(Arg&& arg)
    {
        using reference = V<Derived>&;

        // 14DEC26 MB DEBT: I think we need to consider a clamp operation here sometimes
        return assign(std::forward<Arg>(arg),
            [](reference lhs, const auto& rhs) { lhs *= rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator/=(Arg&& arg)
    {
        using reference = V<Derived>&;

        return assign(std::forward<Arg>(arg),
            [](reference lhs, const auto& rhs) { lhs /= rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator+=(Arg&& addend)
    {
        using reference = V<Derived>&;

        return assign(std::forward<Arg>(addend),
            [](reference lhs, const auto& rhs) { lhs += rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN Derived& operator-=(Arg&& subtrahend)
    {
        using reference = V<Derived>&;

        return assign(std::forward<Arg>(subtrahend),
            [](reference lhs, const auto& rhs) { lhs -= rhs; });
    }
};

template <class Derived>
class assign_ops<Derived, clamped_mode_tag> : public assign_ops<Derived>
{
public:
};

template <class Derived, class T>
class rvalue_ops
{
    template <class Arg>
    using when_operand = detail::ops::when_operand<Derived, Arg>;

    template <class Arg>
    using result_type = detail::ops::rvalue_result_t<Derived, Arg>;

    constexpr const Derived& d() const { return *static_cast<const Derived*>(this); }

    // Converts each op result back to T, so narrow T builds without a narrowing
    // error.  rhs is generic since it's either a scalar or an rhs element
    template <class Arg, class Op>
    constexpr result_type<Arg> rvalue(Arg&& arg, Op&& op) const
    {
        using value_type = typename Derived::value_type;
        using result = result_type<Arg>;

        // Promoting to the tagged rhs must not narrow or widen elements
        static_assert(std::is_same_v<value_type, typename result::value_type>,
            "tagged rhs needs the same element type as the untagged lhs");

        return detail::ops::rvalue_as<result>(d(), std::forward<Arg>(arg),
            [op = std::forward<Op>(op)](const value_type& lhs, const auto& rhs)
            { return value_type(op(lhs, rhs)); });
    }

public:
    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN result_type<Arg> operator*(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs * rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN result_type<Arg> operator/(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs / rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN result_type<Arg> operator+(Arg&& addend) const
    {
        return rvalue(std::forward<Arg>(addend),
            [](const T& lhs, const auto& rhs) { return lhs + rhs; });
    }

    template <class Arg, when_operand<Arg> = 0>
    constexpr EMBR_DSP_INLINE_FLATTEN result_type<Arg> operator-(Arg&& subtrahend) const
    {
        return rvalue(std::forward<Arg>(subtrahend),
            [](const T& lhs, const auto& rhs) { return lhs - rhs; });
    }
};

/// Both of the above, for a 1D matrix-like Derived
template <class Derived, class T, class Variant = void>
struct matrix :
    assign_ops<Derived, Variant>,
    rvalue_ops<Derived, T>
{
};

}}  // namespace embr::dsp::mixins::inline v1
