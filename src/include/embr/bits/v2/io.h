#pragma once

#include "fwd.h"
#include "detail/io.h"

namespace embr::bits {
inline namespace v2 {

/// Reads n bits starting at bit 'bit' (MSB-first by default).  Signed T
/// sign extends from n bits.  n == 0 returns 0
/// Precondition: n <= bits in T
template <class T, bit_order Order = bit_order::msb>
constexpr T read(const uint8_t* p, unsigned bit, unsigned n)
{
    static_assert(detail::v2::is_bit_integer<T>,
        "T must be an integer type other than bool");

    using U = estd::make_unsigned_t<T>;

    return detail::v2::convert<T>(detail::v2::bit_io<Order>::template read<U>(p, bit, n), n);
}

/// Writes the low n bits of value at bit 'bit' (MSB-first by default),
/// preserving surrounding bits.  n == 0 is a no-op
/// Precondition: n <= bits in T
template <bit_order Order = bit_order::msb, class T>
constexpr void write(uint8_t* p, unsigned bit, unsigned n, T value)
{
    static_assert(detail::v2::is_bit_integer<T>,
        "T must be an integer type other than bool");

    using U = estd::make_unsigned_t<T>;

    detail::v2::bit_io<Order>::template write<U>(p, bit, n, static_cast<U>(value));
}

}
} // namespace embr::bits
