#pragma once

#include <cstddef>
#include <type_traits>
#include <utility>

namespace embr::dsp { namespace detail { inline namespace v1 {

// c++17 twin of concepts::FixedIndexable, not used yet
template <class V, class = void>
struct is_fixed_indexable : std::false_type {};

template <class V>
struct is_fixed_indexable<V, std::void_t<
    decltype(std::declval<V&>()[size_t{}]),
    std::integral_constant<size_t, std::remove_cv_t<V>::size()>>> : std::true_type {};

template <class V>
constexpr bool is_fixed_indexable_v = is_fixed_indexable<std::remove_reference_t<V>>::value;

}}}
