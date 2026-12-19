#pragma once

#include <estd/cstdint.h>

#include <cstddef>
#include <limits>
#include <type_traits>

namespace embr::ux::text {

/// Decodes one codepoint and advances *it past it.  it points to a forward
/// iterator over bytes (char, unsigned char or uint8_t).  Malformed input
/// decodes as U+FFFD one byte at a time.  T narrower than 32 bits can't hold
/// a 4-byte sequence, so a well-formed one decodes as a single U+FFFD.
///
/// Without end, input is NUL-terminated.  Precondition: **it != 0
/// With end, decoding never reads at or past end and input need not be
/// NUL-terminated; a sequence running past end is truncated.
/// Precondition: *it != end
template <class T = uint32_t, class It, class End = std::nullptr_t>
constexpr T next_codepoint(It* it, [[maybe_unused]] End end = nullptr)
{
    static_assert(std::is_integral_v<T> && std::is_unsigned_v<T> &&
        std::numeric_limits<T>::digits >= 16,
        "T must be an unsigned integral type of at least 16 bits");

    constexpr bool bounded = !std::is_same_v<End, std::nullptr_t>;
    constexpr bool narrow = std::numeric_limits<T>::digits < 32;

    It cur = *it;
    const unsigned lead = static_cast<unsigned char>(*cur);
    unsigned length = 0;
    T c = 0;

    if(lead < 0x80)                 { ++*it; return static_cast<T>(lead); }
    else if((lead & 0xE0) == 0xC0)  { length = 2; c = lead & 0x1F; }
    else if((lead & 0xF0) == 0xE0)  { length = 3; c = lead & 0x0F; }
    else if((lead & 0xF8) == 0xF0)  { length = 4; c = lead & 0x07; }
    else                            { ++*it; return 0xFFFD; }

    for(unsigned i = 1; i < length; ++i)
    {
        ++cur;

        // Sequence runs past end
        if constexpr(bounded)
            if(cur == end)          { ++*it; return 0xFFFD; }

        const unsigned b = static_cast<unsigned char>(*cur);

        // Also stops at the terminator, which isn't a continuation byte
        if((b & 0xC0) != 0x80)      { ++*it; return 0xFFFD; }

        c = static_cast<T>((c << 6) | (b & 0x3F));
    }

    *it = ++cur;

    // Only 4-byte sequences overflow 16 bits; their truncated value is discarded
    if constexpr(narrow)
        if(length == 4) return 0xFFFD;

    return c;
}

}
