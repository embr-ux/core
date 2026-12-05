#pragma once

#include <cstddef>

namespace embr::ux::dsp {

/// Low level 2, 3 and 4 way column vector backed by a plain T[N] array,
/// so size and layout are exactly those of the array
template <class T, std::size_t N>
struct vector;

/// Low level R x C (2..4 each) matrix backed by a plain T[R][C] array,
/// row major
template <class T, std::size_t R, std::size_t C = R>
struct matrix;

}
