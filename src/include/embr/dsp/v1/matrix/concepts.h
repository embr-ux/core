#pragma once

#include "fwd.h"

#include <embr/ux/detail/extent.h>

#include <estd/internal/macros.h>

#include <cstddef>
#if __cpp_concepts
#include <concepts>
#endif
#include <type_traits>
#include <utility>

// FixedIndexable: 'v[i]' with a std::size_t i, plus a constexpr static size()
// giving the element count.  A real concept under c++20; detail::is_fixed_indexable
// detects the same thing under c++17

namespace embr::dsp { namespace detail { inline namespace v1 {

template <class V, class = void>
struct is_fixed_indexable : std::false_type {};

template <class V>
struct is_fixed_indexable<V, std::void_t<
    decltype(std::declval<V&>()[std::size_t{}]),
    std::integral_constant<std::size_t, std::remove_cv_t<V>::size()>>> : std::true_type {};

template <class V>
constexpr bool is_fixed_indexable_v = is_fixed_indexable<std::remove_reference_t<V>>::value;

/// Element count of a FixedIndexable via ux::detail::extent_of, 0 for anything else
template <class V, bool = is_fixed_indexable<V>::value>
struct fixed_extent : std::integral_constant<std::size_t, 0> {};

template <class V>
struct fixed_extent<V, true> :
    std::integral_constant<std::size_t, embr::ux::detail::extent_of_t<V>::value()> {};

template <class V>
constexpr std::size_t fixed_extent_v = fixed_extent<std::remove_cv_t<std::remove_reference_t<V>>>::value;

}}

#if __cpp_concepts

inline namespace v1 { namespace concepts {

template <class T>
concept FixedIndexable = requires(T& v)
{
    v[std::size_t{}];
    typename std::integral_constant<std::size_t, std::remove_cv_t<T>::size()>;
};

}}
#endif

}
