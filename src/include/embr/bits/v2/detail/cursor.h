#pragma once

#include "../fwd.h"

#include <estd/type_traits.h>

namespace embr::bits {
namespace detail { inline namespace v2 {

namespace cursor_kind {

template <unsigned Bits>
inline constexpr bool divides_byte = Bits == 1 || Bits == 2 || Bits == 4;

}

/// Moves a normalized { byte, bit in 0..7 } position by delta bits, which
/// may be negative.  Floor division keeps the bit offset in 0..7
inline constexpr void advance_bits(int delta, int& bytes, unsigned& bit)
{
    const int total = int(bit) + delta;
    int b = total / 8;
    int r = total % 8;

    if(r < 0)   { r += 8; --b; }  // negative remainder: make it a floor division

    bytes = b;
    bit = unsigned(r);
}

/// SFINAE gate for mutating methods of writable cursors
template <class Ptr, class R = void>
using when_writable = estd::enable_if_t<
    !estd::is_const<estd::remove_pointer_t<Ptr>>::value, R>;

template <class Ptr>
inline constexpr bool pointer_is_const =
    estd::is_const<estd::remove_pointer_t<Ptr>>::value;

} // namespace v2
} // namespace detail
} // namespace embr::bits
