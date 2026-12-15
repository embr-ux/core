#pragma once

#include "fwd.h"
#include "mixins.h"

#include <cstddef>
#include <utility>

namespace embr::dsp {

namespace detail { inline namespace v1 {

/// 1D: N way column vector backed by a plain T[N] array.  Operators return
/// matrix_derived_t<Tag, T, N>, so a type deriving from this can be returned
/// by tagging it (see fwd.h)
template <class Tag, class T, size_t N>
struct matrix<Tag, T, N> :
    mixins::assign_ops<matrix_derived_t<Tag, T, N>, T, N>,
    mixins::rvalue_ops<matrix_derived_t<Tag, T, N>, T, N>
{
    static_assert(N > 0, "matrix dims must be non zero");

    using value_type = T;
    using size_type = size_t;
    using this_type = matrix;
    using derived_type = matrix_derived_t<Tag, T, N>;
    using tag = Tag;

    // Public for direct element access
    value_type values[N];

    static constexpr size_type size() { return N; }

    constexpr value_type& operator[](size_type i) { return values[i]; }
    constexpr const value_type& operator[](size_type i) const { return values[i]; }

    matrix() = default;
    matrix(const matrix&) = default;

    template <
        typename... Args,
        std::enable_if_t<(std::is_convertible_v<Args, value_type> && ...), int> = 0
        >
    EMBR_DSP_INLINE constexpr matrix(Args&&... args) :
        values{static_cast<value_type>(std::forward<Args>(args))...}
    {
    }
};

}}   // detail::inline v1

inline namespace v1 {

/// 1D: N way column vector backed by a plain T[N] array
template <class T, std::size_t N>
struct matrix<T, N> : detail::v1::matrix<void, T, N>
{
    using base_type = detail::v1::matrix<void, T, N>;
    using base_type::base_type;

    using base_type::operator =;
};

}

}
