#pragma once

// 13DEC26 MB DEBT: Getting at AGGRESSIVE_INLINE things, but he will be moving
#include <embr/dsp/precalc/config.h>

#include <cstddef>
#include <type_traits>

namespace embr::dsp {

namespace detail { inline namespace v1 {

template <class Matrix>
struct matrix_traits;

template <class Tag, class T, size_t... dims>
struct matrix;

}}

inline namespace v1 {

template <auto V>
using integral_value = std::integral_constant<decltype(V), V>;

/// Low level matrix backed by a plain T array of the given dims, so size and
/// layout are exactly those of the array.  Only 1D and 2D are specialized
template <class T, std::size_t... dims>
struct matrix;

}

}
