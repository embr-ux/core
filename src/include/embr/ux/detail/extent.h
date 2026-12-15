#pragma once

#include <cassert>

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

}
