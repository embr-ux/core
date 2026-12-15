#pragma once

// 13DEC26 MB DEBT: Getting at AGGRESSIVE_INLINE things, but he will be moving
#include <embr/dsp/precalc/config.h>

#include <cstddef>

namespace embr::dsp {

namespace detail { inline namespace v1 {

template <class Tag, class T, size_t... dims>
struct matrix;

/// Names the type that a tagged matrix's operators return.  Specialize on a
/// Tag to have them return a type derived from matrix<Tag, T, dims...>
template <class Tag, class T, size_t... dims>
struct matrix_derived
{
    using type = matrix<Tag, T, dims...>;
};

template <class Tag, class T, size_t... dims>
using matrix_derived_t = typename matrix_derived<Tag, T, dims...>::type;

}}

inline namespace v1 {

/// Low level matrix backed by a plain T array of the given dims, so size and
/// layout are exactly those of the array.  Only 1D and 2D are specialized
template <class T, std::size_t... dims>
struct matrix;

}

}
