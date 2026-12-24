#pragma once

#include "fwd.h"
#include "mixins.h"

#include <cstddef>
#include <utility>

namespace embr::dsp {

namespace detail { inline namespace v1 {

/// 1D: N way column vector backed by a plain T[N] array.  No operator
/// mixins here; each leaf type lists them with itself as Derived
template <class Tag, class T, size_t N>
struct matrix<Tag, T, N>
{
    static_assert(N > 0, "matrix dims must be non zero");

    using value_type = T;
    using const_reference = const value_type&;
    using size_type = size_t;
    using this_type = matrix;
    using tag = Tag;

    // Public for direct element access
    value_type values[N];

    static constexpr size_type size() { return N; }

    constexpr value_type& operator[](size_type i) { return values[i]; }
    constexpr const_reference operator[](size_type i) const { return values[i]; }

    template <size_t I>
    constexpr const_reference channel() const
    {
        static_assert(I < N);

        return values[I];
    }

    matrix() = default;
    matrix(const matrix&) = default;
    matrix& operator=(const matrix&) = default;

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
template <class T, size_t N>
struct matrix<T, N> :
    detail::v1::matrix<void, T, N>,
    mixins::matrix<matrix<T, N>, T>
{
    using base_type = detail::v1::matrix<void, T, N>;
    using base_type::base_type;
};

// Helper just for CTAD.  Aliased CTAD was added in c++20 P1814R0
template <class T, size_t N>
//struct mat1d : matrix<T, N> { using matrix<T, N>::matrix; };
struct mat1d : matrix<T, N>
{
    using base_type = matrix<T, N>;
    using base_type::base_type;

    constexpr mat1d(const matrix<T, N>& copy_from) : base_type(copy_from) {}
};

template <class T, class ...Values>
mat1d(T v1, Values...values) -> mat1d<T, sizeof...(Values) + 1>;

}

}
