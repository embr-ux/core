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

template <class T>
using remove_cvref_t = std::remove_cv_t<std::remove_reference_t<T>>;

/// T::tag if present, else void, so untagged types count as void
template <class T, class = void>
struct tag_of { using type = void; };

template <class T>
struct tag_of<T, std::void_t<typename T::tag>> { using type = typename T::tag; };

template <class T>
using tag_of_t = typename tag_of<remove_cvref_t<T>>::type;

/// Same tag, or either is void (untagged plays nice with everyone).  c++17 twin of
/// concepts::CompatibleTag
template <class LhsTag, class RhsTag>
constexpr bool is_compatible_tag_v =
    std::is_same_v<LhsTag, RhsTag> || std::is_void_v<LhsTag> || std::is_void_v<RhsTag>;

/// Class (not alias) so a CRTP base can use it before Derived is complete
template <class V, class RHS>
struct operands_compatible : std::bool_constant<is_compatible_tag_v<tag_of_t<V>, tag_of_t<RHS>>> {};

/// Tagged operand wins: an untagged V with a tagged RHS yields the RHS's type
template <class V, class RHS, class = void>
struct rvalue_result { using type = V; };

template <class V, class RHS>
struct rvalue_result<V, RHS, std::enable_if_t<
    std::is_void_v<tag_of_t<V>> && !std::is_void_v<tag_of_t<RHS>>>>
{
    using type = remove_cvref_t<RHS>;
};

template <class V, class RHS>
using rvalue_result_t = typename rvalue_result<V, RHS>::type;

}}}
