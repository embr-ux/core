#pragma once

// Moving values between full scales: one integer range onto another, and
// 0..1 floats onto integers

#include "fwd.h"

#include <estd/type_traits.h>

#include <cassert>
#include <limits>

namespace embr::math {

/// v of 0..from_max as 0..to_max, rounded to nearest with halves up.  Both
/// ends map to both ends, and widening then narrowing is lossless.  Computes
/// in Int (at least unsigned) and asserts v * to_max + from_max / 2 fits,
/// rather than widening further, so 32 bit callers don't pay for 64 bit math
template <class Int>
EMBR_MATH_INLINE constexpr Int rescale(Int v, Int from_max, Int to_max)
{
    static_assert(estd::is_unsigned<Int>::value, "rescale: unsigned integers only");

    // What the arithmetic promotes to anyway
    using work_type = estd::common_type_t<Int, unsigned>;

    assert(from_max > 0);
    assert(v <= from_max);
    assert(to_max == 0 || work_type(v) <= (std::numeric_limits<work_type>::max() - work_type(from_max / 2)) / to_max);

    return Int((work_type(v) * to_max + from_max / 2) / from_max);
}

/// v clamped to 0..1.  NaN comes out 0 on purpose, where std::clamp and
/// estd::clamp would pass it through
template <class Float>
EMBR_MATH_INLINE constexpr Float clamp_unit(Float v)
{
    static_assert(estd::is_floating_point<Float>::value, "clamp_unit: floating point only");

    return v > Float(0) ? (v < Float(1) ? v : Float(1)) : Float(0);
}

/// 0..1 v as 0..max, rounded to nearest after clamping (see clamp_unit)
template <class Int, class Float>
EMBR_MATH_INLINE constexpr Int quantize(Float v, Int max)
{
    static_assert(estd::is_unsigned<Int>::value, "quantize: unsigned integers only");

    return Int(clamp_unit(v) * Float(max) + Float(0.5));
}

}
