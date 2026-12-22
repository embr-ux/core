#pragma once

#include "../fwd.h"
#include "../io.h"
#include "../detail/io.h"
#include "../detail/cursor.h"

#include <climits>

namespace embr::bits { inline namespace v2 {

//
// Runtime width: any n, fields may straddle bytes
//
template <class Ptr, bit_order order_>
class cursor<Ptr, 0, order_>
{
public:
    static constexpr unsigned bits = 0;
    static constexpr bit_order order = order_;
    static constexpr bool is_const = detail::v2::pointer_is_const<Ptr>;

    using pointer = Ptr;

private:
    Ptr p_;
    uint8_t bit_;  // bit offset from the MSB of *p_, always 0..7

public:
    /// bit may be any offset from p; it is normalized to p + bit / 8, bit % 8
    constexpr explicit cursor(Ptr p, unsigned bit = 0) :
        p_{p + (bit >> 3)},
        bit_{uint8_t(bit & 7)}
    {}

    constexpr Ptr byte_ptr() const { return p_; }
    constexpr unsigned bit_offset() const { return bit_; }

    /// Reads n bits without moving
    template <class T>
    constexpr T peek(unsigned n) const { return embr::bits::read<T, order_>(p_, bit_, n); }

    /// Writes the low n bits of v without moving
    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(unsigned n, T v) const
    {
        embr::bits::write<order_>(p_, bit_, n, v);
    }

    /// Moves by n bits; n may be negative
    constexpr cursor& advance(int n)
    {
        int bytes = 0;
        unsigned bit = 0;

        bit = bit_;
        detail::v2::advance_bits(n, &bytes, &bit);
        p_ += bytes;
        bit_ = uint8_t(bit);
        return *this;
    }

    constexpr cursor& next(unsigned n) { return advance(int(n)); }
    constexpr cursor& prev(unsigned n) { return advance(-int(n)); }

    /// Moves forward to the next byte boundary, if not already on one
    constexpr cursor& align_byte()
    {
        if(bit_ != 0)   { ++p_; bit_ = 0; }
        return *this;
    }

    /// Reads n bits and moves past them
    template <class T>
    constexpr T read(unsigned n)
    {
        const T v = peek<T>(n);

        advance(int(n));
        return v;
    }

    /// Writes the low n bits of v and moves past them
    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> write(unsigned n, T v)
    {
        put(n, v);
        advance(int(n));
    }
};

} // namespace embr::bits::v2
} // namespace embr::bits
