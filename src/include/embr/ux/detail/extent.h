#pragma once

#include <cassert>
#include <cstddef>
#include <type_traits>
#include <utility>

namespace embr::ux::detail {

/// A count fixed at compile time as v, or held at runtime when v is T(-1).
/// Meant to be inherited, so the fixed one costs nothing.  Tag tells apart two
/// bases with the same T and v
template <class T, T v, class Tag = void, bool dynamic = v == T(-1)>
struct extent
{
    // Takes the runtime value only to check it against v
    constexpr extent(T value) { assert(value == v); (void)value; }
    static constexpr T value() { return v; }
};

template <class T, T v, class Tag>
struct extent<T, v, Tag, true>
{
    T v_;
    constexpr extent(T value) : v_{value} {}
    constexpr T value() const { return v_; }
};

/// Tags an element count extent
struct size_tag {};

namespace internal {

// Deduces N from a public extent<std::size_t, N, size_tag> base
// DEBT: private or ambiguous size_tag bases are silently skipped
template <std::size_t N>
extent<std::size_t, N, size_tag> size_extent_base(const extent<std::size_t, N, size_tag>*);

template <class V, class = void>
struct extent_of_size
{
    using type = extent<std::size_t, std::size_t(-1), size_tag>;
};

template <class V>
struct extent_of_size<V, std::void_t<std::integral_constant<std::size_t, V::size()>>>
{
    using type = extent<std::size_t, V::size(), size_tag>;
};

template <class V, class = void>
struct extent_of : extent_of_size<V> {};

template <class V>
struct extent_of<V, std::void_t<decltype(size_extent_base(std::declval<V*>()))>>
{
    using type = decltype(size_extent_base(std::declval<V*>()));
};

}

/// V's size_tag extent: its own extent base, else from a constexpr static
/// size(), else dynamic
template <class V>
struct extent_of : internal::extent_of<std::remove_cv_t<std::remove_reference_t<V>>> {};

template <class V>
using extent_of_t = typename extent_of<V>::type;

}
