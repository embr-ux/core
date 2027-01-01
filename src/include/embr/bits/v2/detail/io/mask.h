#pragma once

#include "fwd.h"

namespace embr::bits::detail { inline namespace v2 {

/// Low n bits set; n may be 0 or bits_of<U>
template <class U>
constexpr U low_mask(unsigned n)
{
    if(n == 0)  return 0;
    if(n >= bits_of<U>) return U(~U(0));  // U(1) << n would be undefined for n == bits_of<U>
    return U((U(1) << n) - 1);
}

/// Sign extends an n-bit value within U: (v ^ sign) - sign
template <class U>
constexpr U sign_extend(U v, unsigned n)
{
    if(n == 0 || n >= bits_of<U>)    return v;

    const U sign = U(U(1) << (n - 1));

    return U((v ^ sign) - sign);
}

/// Converts a raw n-bit field in U to T.  Sign extension happens in T's own
/// unsigned type, so a signed T wider than U still comes out negative
template <class T, class U>
constexpr T convert(U v, unsigned n)
{
    if constexpr(estd::numeric_limits<T>::is_signed)
    {
        using UnsignedT = estd::make_unsigned_t<T>;  // widen first so the sign bit lands inside T

        return static_cast<T>(sign_extend<UnsignedT>(static_cast<UnsignedT>(v), n));
    }
    else
        return static_cast<T>(v);
}

}}
