#pragma once

#include <estd/cstdint.h>

#include <cstddef>
#include <limits>
#include <type_traits>

namespace embr::ux::text {

/// Decodes one codepoint and advances *s past it.  Malformed input decodes
/// as U+FFFD one byte at a time.  T narrower than 32 bits can't hold a 4-byte
/// sequence, so a well-formed one decodes as a single U+FFFD.
///
/// Without end, input is NUL-terminated.  Precondition: **s != 0
/// With end, decoding never reads at or past end and input need not be
/// NUL-terminated; a sequence running past end is truncated.
/// Precondition: *s < end
template <class T = uint32_t, class End = std::nullptr_t>
inline T next_codepoint(const char** s, [[maybe_unused]] End end = nullptr)
{
    static_assert(std::is_integral_v<T> && std::is_unsigned_v<T> &&
        std::numeric_limits<T>::digits >= 16,
        "T must be an unsigned integral type of at least 16 bits");

    constexpr bool bounded = !std::is_same_v<End, std::nullptr_t>;
    constexpr bool narrow = std::numeric_limits<T>::digits < 32;

    const unsigned char* p = reinterpret_cast<const unsigned char*>(*s);
    const unsigned lead = p[0];
    unsigned length;
    T c;

    if(lead < 0x80)                 { *s += 1; return static_cast<T>(lead); }
    else if((lead & 0xE0) == 0xC0)  { length = 2; c = lead & 0x1F; }
    else if((lead & 0xF0) == 0xE0)  { length = 3; c = lead & 0x0F; }
    else if((lead & 0xF8) == 0xF0)  { length = 4; c = lead & 0x07; }
    else                            { *s += 1; return 0xFFFD; }

    if constexpr(bounded)
        if(std::size_t(end - *s) < length)   { *s += 1; return 0xFFFD; }

    for(unsigned i = 1; i < length; ++i)
    {
        // Also stops at the terminator, which isn't a continuation byte
        if((p[i] & 0xC0) != 0x80)   { *s += 1; return 0xFFFD; }

        c = static_cast<T>((c << 6) | (p[i] & 0x3F));
    }

    *s += length;

    // Only 4-byte sequences overflow 16 bits; their truncated value is discarded
    if constexpr(narrow)
        if(length == 4) return 0xFFFD;

    return c;
}

}
