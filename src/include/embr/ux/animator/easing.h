#pragma once

#include "fwd.h"

namespace embr::ux::animator {

/// Easing curves: take linear progress 0..1 and shape it, still 0..1.
/// Generic over Scalar so float, double or fixed point all work.  Sine
/// curves wait for fixed point, via embr's sin lookup table
namespace easing {

template <class Scalar>
constexpr Scalar linear(Scalar t)
{
    return t;
}

/// Quadratic, slow start
template <class Scalar>
constexpr Scalar in(Scalar t)
{
    return t * t;
}

/// Quadratic, slow finish
template <class Scalar>
constexpr Scalar out(Scalar t)
{
    const Scalar u = Scalar(1) - t;

    return Scalar(1) - u * u;
}

/// Quadratic, slow start and slow finish
template <class Scalar>
constexpr Scalar in_out(Scalar t)
{
    const Scalar half = Scalar(1) / Scalar(2);

    if(t < half)    return Scalar(2) * t * t;

    const Scalar u = Scalar(1) - t;

    return Scalar(1) - Scalar(2) * u * u;
}

}

/// Linear interpolation from 'from' to 'to' at progress t
template <class Scalar>
constexpr Scalar lerp(Scalar from, Scalar to, Scalar t)
{
    return from + (to - from) * t;
}

}
