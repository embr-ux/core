#pragma once

#include "word.h"

namespace embr::bits::detail { inline namespace v2 {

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

// Direct byte loop for short runs, avoiding a memcpy call per period
template <unsigned period>
inline void fill_bytes(uint8_t* p, std::size_t periods, const uint8_t* pattern)
{
    for(; periods != 0; --periods, p += period)
    {
        for(unsigned i = 0; i < period; ++i)
            p[i] = pattern[i];
    }
}

// Prepopulates a small uint8_t stack buffer with tiled periods and copies in chunks
// Beats per-period memcpy for period >= 4, especially at -Os and on Xtensa
template <unsigned period>
inline void fill_buffered(uint8_t* p, std::size_t n, const uint8_t* pattern)
{
    constexpr unsigned chunk_periods = fill_buf_bytes / period;
    constexpr std::size_t chunk = chunk_periods * period;

    alignas(4) uint8_t buf[chunk];
    uint8_t* bp = buf;

    for(unsigned k = 0; k < chunk_periods; ++k, bp += period)
    {
        for(unsigned i = 0; i < period; ++i)
            bp[i] = pattern[i];
    }

    for(; n >= chunk; n -= chunk, p += chunk)
        std::memcpy(p, buf, chunk);

    if(n != 0)
        std::memcpy(p, buf, n);
}

// Repeats pattern[0..period) over 'periods' periods starting at byte-aligned p
template <unsigned period>
inline void fill_periods(uint8_t* p, std::size_t periods, const uint8_t* pattern)
{
    const std::size_t n = periods * period;

    if(n == 0)  return;

    if constexpr(period == 1)
    {
        std::memset(p, pattern[0], n);
        return;
    }

    if(all_equal(pattern, period))
    {
        std::memset(p, pattern[0], n);
        return;
    }

    if constexpr(period == 2)
    {
        if(n >= fill_word_min_bytes)
        {
            fill_words2(p, n, pattern[0], pattern[1]);
            return;
        }
    }
    else if constexpr(period == 3)
    {
        if(n >= fill_word_min_bytes)
        {
            fill_words3(p, n, pattern[0], pattern[1], pattern[2]);
            return;
        }
    }
    else if constexpr(period <= fill_buf_bytes / 2)
    {
        constexpr std::size_t chunk = (fill_buf_bytes / period) * period;

        if(n >= chunk)
        {
            fill_buffered<period>(p, n, pattern);
            return;
        }
    }

    fill_bytes<period>(p, periods, pattern);
}

} // namespace embr::bits::detail::v2
} // namespace embr::bits::detail
