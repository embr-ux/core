#pragma once

#include "fwd.h"
#include "mask.h"

#include "../../fwd.h"

#include <estd/limits.h>
#include <estd/type_traits.h>

#include <cassert>
#include <climits>

namespace embr::bits {

/// Helpers private to v2, kept in their own inline namespace inside
/// embr::bits::detail (shared with malachi-iot/embr's embr::bits::detail)
namespace detail { inline namespace v2 {

template <>
struct bit_io<bit_order::msb>
{
    /// Reads n bits as unsigned U, touching only the bytes spanned.
    /// Precondition: n <= bits_of<U>, or n <= 8 when U is narrower
    template <class U>
    static constexpr U read(const uint8_t* p, unsigned bit, unsigned n)
    {
        assert(n <= bits_of<U>);

        if(n == 0)  return 0;

        p += bit >> 3;
        bit &= 7;

        // 1-byte U spans at most 15 bits, so it always fits the 16-bit window
        if constexpr(sizeof(U) > 1)
        {
            if(bit + n > 16)
            {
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
        }

        // One or two bytes: a 16-bit big-endian window starting at *p
        unsigned v = unsigned(*p) << 8;  // first byte in the top half of the window

        if(bit + n > 8) v |= p[1];  // second byte only when the field reaches it

        return U(v >> (16 - bit - n)) & low_mask<U>(n);  // moves the field down to the bottom of the window
    }

    /// Writes the low n bits of value, leaving surrounding bits alone and
    /// touching only the bytes spanned
    template <class U>
    static constexpr void write(uint8_t* p, unsigned bit, unsigned n, U value)
    {
        assert(n <= bits_of<U>);

        if(n == 0)  return;

        p += bit >> 3;
        bit &= 7;

        // 1-byte U spans at most 15 bits, so it always fits the 16-bit window
        if constexpr(sizeof(U) > 1)
        {
            if(bit + n > 16)
            {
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

                return;
            }
        }

        // Field placed at the bottom of a 16-bit window starting at *p
        const unsigned shift = 16 - bit - n;
        const unsigned v = unsigned(value & low_mask<U>(n)) << shift;
        const unsigned m = unsigned(low_mask<uint16_t>(n)) << shift;  // field mask in the same 16-bit window

        *p = uint8_t((*p & ~(m >> 8)) | (v >> 8));

        if(bit + n > 8) p[1] = uint8_t((p[1] & ~m) | v);  // second byte only when the field reaches it
    }
};

// bit_io<bit_order::lsb> intentionally left undefined for now

} // namespace v2
} // namespace embr::bits::detail
} // namespace embr::bits
