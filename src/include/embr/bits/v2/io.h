#pragma once

#include "fwd.h"

#include <estd/limits.h>
#include <estd/type_traits.h>

#include <climits>

namespace embr::bits {

/// Helpers private to v2, kept in their own inline namespace inside
/// embr::bits::detail (shared with malachi-iot/embr's embr::bits::detail)
namespace detail {
inline namespace v2 {

/// Smallest unsigned type holding Bits bits
template <unsigned Bits>
using default_uint_t =
    estd::conditional_t<Bits <= 8, uint8_t,
    estd::conditional_t<Bits <= 16, uint16_t,
    estd::conditional_t<Bits <= 32, uint32_t, uint64_t>>>;

template <class U>
inline constexpr unsigned bits_of = sizeof(U) * CHAR_BIT;

/// Low n bits set; n may be 0 or bits_of<U>
template <class U>
constexpr U low_mask(unsigned n)
{
    if(n == 0)  return 0;
    if(n >= bits_of<U>) return U(~U(0));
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
        using UnsignedT = estd::make_unsigned_t<T>;

        return static_cast<T>(sign_extend<UnsignedT>(static_cast<UnsignedT>(v), n));
    }
    else
        return static_cast<T>(v);
}

template <class T>
inline constexpr bool is_bit_integer =
    estd::numeric_limits<T>::is_integer && !estd::is_same<T, bool>::value;

/// MSB-first primitives.  Bit 'bit' lives in p[bit / 8], counted from the
/// most significant bit of that byte
template <bit_order Order>
struct bit_io;

template <>
struct bit_io<bit_order::msb>
{
    /// Reads n bits as unsigned U, touching only the bytes spanned.
    /// Precondition: n <= bits_of<U>, or n <= 8 when U is narrower
    template <class U>
    static constexpr U read(const uint8_t* p, unsigned bit, unsigned n)
    {
        if(n == 0)  return 0;

        p += bit >> 3;
        bit &= 7;

        if(n <= 8)
        {
            // At most two bytes: the field ends at most 7 + 8 bits in
            unsigned v = unsigned(*p) << 8;

            if(bit + n > 8) v |= p[1];

            return U(v >> (16 - bit - n)) & low_mask<U>(n);
        }

        // Wide fields accumulate in U itself (at least 16 bits here).
        // First byte: its low 8 - bit bits
        U v = U(*p & ((1u << (8 - bit)) - 1));
        unsigned have = 8 - bit;

        ++p;

        while(n - have >= 8)
        {
            v = U((v << 8) | *p++);
            have += 8;
        }

        const unsigned tail = n - have;

        if(tail != 0)   v = U((v << tail) | (*p >> (8 - tail)));

        return v;
    }

    /// Writes the low n bits of value, leaving surrounding bits alone and
    /// touching only the bytes spanned
    template <class U>
    static constexpr void write(uint8_t* p, unsigned bit, unsigned n, U value)
    {
        if(n == 0)  return;

        p += bit >> 3;
        bit &= 7;

        if(n <= 8)
        {
            // Field placed at the bottom of a 16-bit window starting at *p
            const unsigned v = unsigned(value & low_mask<U>(n)) << (16 - bit - n);
            const unsigned m = ((1u << n) - 1) << (16 - bit - n);

            *p = uint8_t((*p & ~(m >> 8)) | (v >> 8));

            if(bit + n > 8) p[1] = uint8_t((p[1] & ~m) | v);
            return;
        }

        const U v = value & low_mask<U>(n);

        // First byte: its low 8 - bit bits take the top bits of the field
        unsigned remaining = n;
        unsigned take = 8 - bit;
        uint8_t m = uint8_t((1u << take) - 1);

        remaining -= take;
        *p = uint8_t((*p & ~m) | unsigned((v >> remaining) & m));
        ++p;

        while(remaining >= 8)
        {
            remaining -= 8;
            *p++ = uint8_t(v >> remaining);
        }

        if(remaining != 0)
        {
            const unsigned shift = 8 - remaining;

            m = uint8_t(((1u << remaining) - 1) << shift);
            *p = uint8_t((*p & ~m) | (unsigned(v & low_mask<U>(remaining)) << shift));
        }
    }
};

// bit_io<bit_order::lsb> intentionally left undefined for now

} // namespace v2
} // namespace detail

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
