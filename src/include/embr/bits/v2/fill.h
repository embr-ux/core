#pragma once

#include "fwd.h"
#include "io.h"
#include "detail/fill.h"

#include <estd/type_traits.h>

#include <climits>
#include <cstddef>

namespace embr::bits { inline namespace v2 {

// Sets count fixed-width elements of bits bits each, from bit bit_off, to the low bits bits of value (msb by default)
template <unsigned bits, bit_order order = bit_order::msb, class T>
void fill(uint8_t* p, unsigned bit_off, T value, std::size_t count)
{
    static_assert(bits > 0, "fill needs a fixed element width");
    static_assert(detail::v2::is_integer<T>,
        "T must be an integer type other than bool");

    if(count == 0)  return;

    p += bit_off >> 3;
    bit_off &= 7;

    // Head: single writes until the next element starts on a byte
    while(bit_off != 0 && count != 0)
    {
        write<order>(p, bit_off, bits, value);
        bit_off += bits;
        p += bit_off >> 3;
        bit_off &= 7;
        --count;
    }

    constexpr unsigned period = detail::v2::period_bytes(bits);
    constexpr unsigned per_period = period * CHAR_BIT / bits;  // elements in one period

    // Short runs: one element at a time beats building and repeating a pattern
    if constexpr(period != 1)  // period 1 widths (1, 2, 4, 8) fill whole bytes directly
    {
        if(count < detail::v2::fill_element_min)
        {
            for(; count != 0; --count)
            {
                write<order>(p, bit_off, bits, value);
                bit_off += bits;
                p += bit_off >> 3;
                bit_off &= 7;
            }
            return;
        }
    }

    if(count >= per_period)
    {
        // One period of the value, built from single writes at bit 0
        uint8_t pattern[period] = {};

        for(unsigned i = 0; i < per_period; ++i)
            write<order>(pattern, i * bits, bits, value);

        const std::size_t periods = count / per_period;

        detail::v2::fill_periods<period>(p, periods, pattern);
        p += periods * period;
        count -= periods * per_period;
    }

    // Tail: fewer than one period of elements, exact-span writes
    for(unsigned i = 0; i < count; ++i)
        write<order>(p, i * bits, bits, value);
}

} // namespace embr::bits::v2
} // namespace embr::bits
