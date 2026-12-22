#pragma once

#include "../fwd.h"

#include <estd/type_traits.h>

namespace embr::bits {
namespace detail { inline namespace v2 {

namespace cursor_kind {

template <unsigned bits>
inline constexpr bool divides_byte = bits == 1 || bits == 2 || bits == 4;

}

/// Moves a normalized { byte, bit in 0..7 } position by delta bits, which
/// may be negative.  Floor division keeps the bit offset in 0..7
inline constexpr void advance_bits(int delta, int* bytes, unsigned* bit)
{
    const int total = int(*bit) + delta;
    // Arithmetic >> 3 and mask give floor division by 8; signed / and % cost a bias or divide
    *bytes = total >> 3;
    *bit = unsigned(total) & 7u;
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
