#pragma once

#include <cassert>

namespace embr::ux::detail {

/// Per Tag extent behavior; specialize on Tag alone.  T(-1) means dynamic by default
template <class Tag, class T>
struct extent_traits
{
    static constexpr T dynamic() { return T(-1); }
};

/// A value fixed at compile time as v, or held at runtime when v is Tag's
/// dynamic().  Meant to be inherited, so the fixed one costs nothing.  Tag tells
/// apart two bases with the same v
template <auto v, class Tag = void,
    bool dynamic = v == extent_traits<Tag, decltype(v)>::dynamic()>
struct extent
{
    using value_type = decltype(v);

    // Takes the runtime value only to check it against v
    constexpr extent(value_type value) { assert(value == v); (void)value; }
    static constexpr value_type value() { return v; }
};

template <auto v, class Tag>
struct extent<v, Tag, true>
{
    using value_type = decltype(v);

    value_type v_;
    constexpr extent(value_type value) : v_{value} {}
    constexpr value_type value() const { return v_; }
};

/// Tags an element count extent
struct size_tag {};

}
