#pragma once

#include <estd/cstdint.h>
#include <estd/type_traits.h>

namespace embr::bits { inline namespace v2 {

/// Order of bits within each byte.  msb: bit 0 is the most significant bit of
/// byte 0 (big-endian bit numbering, as LVGL fonts and gl packed views use)
enum class bit_order { msb, lsb };  // lsb is reserved, bit_io<lsb> not implemented yet

/// Stateful bit cursor.  Bits == 0 is runtime width; Bits 1, 2, 4 are fixed
/// width and byte-dividing; other Bits > 0 are fixed width and straddling
template <class Ptr, unsigned Bits = 0, bit_order Order = bit_order::msb,
    class Enable = void>
class cursor;

template <unsigned Bits = 0, bit_order Order = bit_order::msb>
using reader = cursor<const uint8_t*, Bits, Order>;

template <unsigned Bits = 0, bit_order Order = bit_order::msb>
using writer = cursor<uint8_t*, Bits, Order>;

}
}
