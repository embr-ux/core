#pragma once

#include "fwd.h"
#include "io.h"
#include "detail/fill.h"

#include <estd/type_traits.h>

#include <climits>
#include <cstddef>

namespace embr::bits { inline namespace v2 {

// Sets count fixed-width elements of Bits bits each, from bit bit_off, to the low Bits bits of value (msb by default)
template <unsigned Bits, bit_order Order = bit_order::msb, class T>
void fill(uint8_t* p, unsigned bit_off, T value, std::size_t count)
{
    static_assert(Bits > 0, "fill needs a fixed element width");
    static_assert(detail::v2::is_integer<T>,
        "T must be an integer type other than bool");

    if(count == 0)  return;

    p += bit_off >> 3;
    bit_off &= 7;

    // Head: single writes until the next element starts on a byte
    while(bit_off != 0 && count != 0)
    {
        write<Order>(p, bit_off, Bits, value);
        bit_off += Bits;
        p += bit_off >> 3;
        bit_off &= 7;
        --count;
    }

    constexpr unsigned period = detail::v2::period_bytes(Bits);
    constexpr unsigned per_period = period * CHAR_BIT / Bits;  // elements in one period

    // Short runs: one element at a time beats building and repeating a pattern
    if constexpr(period != 1)  // period 1 widths (1, 2, 4, 8) fill whole bytes directly
    {
        if(count < detail::v2::fill_element_min)
        {
            for(; count != 0; --count)
            {
                write<Order>(p, bit_off, Bits, value);
                bit_off += Bits;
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
            write<Order>(pattern, i * Bits, Bits, value);

        const std::size_t periods = count / per_period;

        detail::v2::fill_periods(p, periods, pattern, period);
        p += periods * period;
        count -= periods * per_period;
    }

    // Tail: fewer than one period of elements, exact-span writes
    for(unsigned i = 0; i < count; ++i)
        write<Order>(p, i * Bits, Bits, value);
}

} // namespace embr::bits::v2
} // namespace embr::bits
