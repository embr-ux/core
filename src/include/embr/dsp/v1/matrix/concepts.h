#pragma once

#include "fwd.h"

#include <estd/internal/macros.h>

#include <cstddef>
#if __cpp_concepts
#include <concepts>
#endif
#include <type_traits>
#include <utility>

// Duck typed contract, a real concept under c++20 via ESTD_CPP_CONCEPT.  Under
// c++17 the concept is not compiled; detail::is_fixed_indexable detects the
// same thing for SFINAE
//
//  FixedIndexable: 'v[i]' with a std::size_t i
//                  'static constexpr size()', usable in a constant expression
//                  A matrix qualifies, and so does any plain struct which
//                  provides both.  What 'size()' counts is up to the type: it
//                  is the number of elements dsp::detail::ops walks

namespace embr::dsp { namespace detail { inline namespace v1 {

template <class V, class = void>
struct is_fixed_indexable : std::false_type {};

template <class V>
struct is_fixed_indexable<V, std::void_t<
    decltype(std::declval<V&>()[std::size_t{}]),
    std::integral_constant<std::size_t, std::remove_cv_t<V>::size()>>> : std::true_type {};

template <class V>
constexpr bool is_fixed_indexable_v = is_fixed_indexable<std::remove_reference_t<V>>::value;

/// Compile time element count of a FixedIndexable.  0 for anything else
template <class V, bool = is_fixed_indexable<V>::value>
struct fixed_extent : std::integral_constant<std::size_t, 0> {};

template <class V>
struct fixed_extent<V, true> :
    std::integral_constant<std::size_t, std::remove_cv_t<V>::size()> {};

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
