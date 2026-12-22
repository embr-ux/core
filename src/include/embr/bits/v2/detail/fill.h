#pragma once

#include "io.h"

#include <estd/cstdint.h>

#include <cstring>

namespace embr::bits {
namespace detail { inline namespace v2 {

// Repeated-value span fill helpers: equal fixed-width elements repeat every period_bytes = Bits / gcd(Bits, 8) bytes

constexpr unsigned gcd(unsigned a, unsigned b)
{
    while(b != 0)
    {
        const unsigned t = a % b;

        a = b;
        b = t;
    }

    return a;
}

constexpr unsigned period_bytes(unsigned bits) { return bits / gcd(bits, 8); }

// Runs of period 2 or 3 shorter than this store a period at a time as bytes
inline constexpr std::size_t fill_word_min_bytes = 24;

// Stack buffer cap for tiling general multi-byte periods into larger memcpy chunks
inline constexpr std::size_t fill_buf_bytes = 64;

// Shorter runs of other widths are written one element at a time
inline constexpr std::size_t fill_element_min = 8;

inline bool all_equal(const uint8_t* p, unsigned n)
{
    for(unsigned i = 1; i < n; ++i)
        if(p[i] != p[0]) return false;

    return true;
}

#if defined(__GNUC__)
using word_alias [[gnu::may_alias]] = uint32_t;  // a word that may alias anything, for well-defined word stores
#endif

// Stores w as the 4 bytes in memory order starting at 4-byte aligned p
inline void store_word(uint8_t* p, uint32_t w)
{
#if defined(__GNUC__)
    // may_alias word store: memcpy becomes a call per word on ESP-IDF's xtensa builds
    *reinterpret_cast<word_alias*>(__builtin_assume_aligned(p, 4)) = w;
#else
    std::memcpy(p, &w, sizeof(w));
#endif
}

// Four bytes in memory order, packed as the word that stores them
inline constexpr uint32_t memory_word(uint32_t b0, uint32_t b1, uint32_t b2, uint32_t b3)
{
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return b0 << 24 | b1 << 16 | b2 << 8 | b3;
#else
    return b0 | b1 << 8 | b2 << 16 | b3 << 24;
#endif
}

// Direct byte loop for short runs, avoiding a memcpy call per period
template <unsigned Period>
inline void fill_bytes(uint8_t* p, std::size_t periods, const uint8_t* pattern)
{
    for(; periods != 0; --periods, p += Period)
    {
        for(unsigned i = 0; i < Period; ++i)
            p[i] = pattern[i];
    }
}

// n bytes of a, b, a, b ... from p (n >= fill_word_min_bytes), via aligned word stores
// 3-instruction loop on RV32, Cortex-M0+/M4 and Xtensa; far faster than per-period memcpy on ESP32
inline void fill_words2(uint8_t* p, std::size_t n, uint32_t a, uint32_t b)
{
    const unsigned head = unsigned(-reinterpret_cast<uintptr_t>(p)) & 3;

    if(head != 0)
    {
        p[0] = uint8_t(a);
        if(head > 1)    p[1] = uint8_t(b);
        if(head > 2)    p[2] = uint8_t(a);
    }

    const uint32_t x = (head & 1) ? b : a;
    const uint32_t y = (head & 1) ? a : b;

    p += head;
    n -= head;

    const uint32_t w = memory_word(x, y, x, y);

    for(; n >= 4; n -= 4, p += 4)
        store_word(p, w);

    if(n != 0)
    {
        p[0] = uint8_t(x);
        if(n > 1)   p[1] = uint8_t(y);
        if(n > 2)   p[2] = uint8_t(x);
    }
}

// n bytes of a, b, c, a, b, c ... from p (n >= fill_word_min_bytes), via aligned word stores as gl's pair fill does
inline void fill_words3(uint8_t* p, std::size_t n, uint32_t a, uint32_t b, uint32_t c)
{
    const unsigned head = unsigned(-reinterpret_cast<uintptr_t>(p)) & 3;

    if(head != 0)
    {
        p[0] = uint8_t(a);
        if(head > 1)    p[1] = uint8_t(b);
        if(head > 2)    p[2] = uint8_t(c);
    }

    // Pattern from the first word on, rotated by head (3 is no rotation)
    uint32_t x = head == 1 ? b : head == 2 ? c : a;
    uint32_t y = head == 1 ? c : head == 2 ? a : b;
    uint32_t z = head == 1 ? a : head == 2 ? b : c;

    p += head;
    n -= head;

    const uint32_t w0 = memory_word(x, y, z, x);
    const uint32_t w1 = memory_word(y, z, x, y);
    const uint32_t w2 = memory_word(z, x, y, z);

#if defined(__riscv)
    // End-pointer loop: RV32 -O2 otherwise adds an extra mv per 12 bytes; other targets keep the counted loop
    if(n >= 12)
    {
        uint8_t* const stop = p + n;
        uint8_t* const end = stop - 12;

        do
        {
            store_word(p, w0);
            store_word(p + 4, w1);
            store_word(p + 8, w2);
            p += 12;
        }
        while(p <= end);

        n = static_cast<std::size_t>(stop - p);
    }
#else
    for(; n >= 12; n -= 12, p += 12)
    {
        store_word(p, w0);
        store_word(p + 4, w1);
        store_word(p + 8, w2);
    }
#endif

    while(n >= 4)
    {
        store_word(p, memory_word(x, y, z, x));
        const uint32_t t = x;

        x = y; y = z; z = t;  // next word starts one byte further into the period
        n -= 4;
        p += 4;
    }

    if(n != 0)
    {
        p[0] = uint8_t(x);
        if(n > 1)   p[1] = uint8_t(y);
        if(n > 2)   p[2] = uint8_t(z);
    }
}

// Prepopulates a small uint8_t stack buffer with tiled periods and copies in chunks
// Beats per-period memcpy for Period >= 4, especially at -Os and on Xtensa
template <unsigned Period>
inline void fill_buffered(uint8_t* p, std::size_t n, const uint8_t* pattern)
{
    constexpr unsigned chunk_periods = fill_buf_bytes / Period;
    constexpr std::size_t chunk = chunk_periods * Period;

    alignas(4) uint8_t buf[chunk];
    uint8_t* bp = buf;

    for(unsigned k = 0; k < chunk_periods; ++k, bp += Period)
    {
        for(unsigned i = 0; i < Period; ++i)
            bp[i] = pattern[i];
    }

    for(; n >= chunk; n -= chunk, p += chunk)
        std::memcpy(p, buf, chunk);

    if(n != 0)
        std::memcpy(p, buf, n);
}

// Repeats pattern[0..Period) over 'periods' periods starting at byte-aligned p
template <unsigned Period>
inline void fill_periods(uint8_t* p, std::size_t periods, const uint8_t* pattern)
{
    const std::size_t n = periods * Period;

    if(n == 0)  return;

    if constexpr(Period == 1)
    {
        std::memset(p, pattern[0], n);
        return;
    }

    if(all_equal(pattern, Period))
    {
        std::memset(p, pattern[0], n);
        return;
    }

    if constexpr(Period == 2)
    {
        if(n >= fill_word_min_bytes)
        {
            fill_words2(p, n, pattern[0], pattern[1]);
            return;
        }
    }
    else if constexpr(Period == 3)
    {
        if(n >= fill_word_min_bytes)
        {
            fill_words3(p, n, pattern[0], pattern[1], pattern[2]);
            return;
        }
    }
    else if constexpr(Period <= fill_buf_bytes / 2)
    {
        constexpr std::size_t chunk = (fill_buf_bytes / Period) * Period;

        if(n >= chunk)
        {
            fill_buffered<Period>(p, n, pattern);
            return;
        }
    }

    fill_bytes<Period>(p, periods, pattern);
}

} // namespace v2
} // namespace detail
} // namespace embr::bits
