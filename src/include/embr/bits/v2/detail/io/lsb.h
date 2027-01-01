#pragma once

#include "mask.h"

#include <cassert>

namespace embr::bits::detail { inline namespace v2 {

template <>
struct bit_io<bit_order::lsb>
{
    /// Reads n bits as unsigned U, touching only the bytes spanned.
    /// Precondition: n <= bits_of<U>, or n <= 8 when U is narrower
    /// @param bit - in msb form
    template <class U>
    static constexpr U read(const uint8_t* p, unsigned bit, unsigned n)
    {
        // lsb modes
        // bit = 1, n = 4 means to expect data:
        // 0b0nnnn000
        // bit = 7, n = 3 means to expect data:
        // 0b00000nnn
        // bit = 8, n = 4 means to expect data:
        // 0b00000nnn 0bn0000000

        assert(n <= bits_of<U>);

        if(n == 0)  return 0;

        p += bit >> 3;  // Increment by all those 8-byte boundaries
        bit &= 7;
        bit = 7 - bit;  // present as msb again

        if constexpr(sizeof(U) > 1)
        {

        }

        if(bit + n <= 8)
        {
            unsigned v = *p;
            unsigned mask = (1 << n) - 1;

            v >>= bit;
            v &= mask;
            return v;
        }

        // 1-byte U spans at most 15 bits, so it always fits the 16-bit window
        //unsigned v = unsigned(*p) << 8 | p[1];

        // One or two bytes: a 16-bit big-endian window starting at *p
        unsigned v = unsigned(p[-1]) << 8;  // first byte in the top half of the window

        if(bit + n > 8) v |= *p;  // second byte only when the field reaches it

        unsigned shifter = 16 - bit - n;

        return U(v >> shifter) & low_mask<U>(n);  // moves the field down to the bottom of the window
    }
};

}}
