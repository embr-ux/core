#pragma once

#include "../fwd.h"
#include "../io.h"
#include "../detail/io.h"
#include "../detail/cursor.h"
#include "../fill.h"

#include <climits>
#include <cstddef>

namespace embr::bits { inline namespace v2 {

//
// Fixed width not dividing a byte (3, 6, 12, ...): elements may straddle bytes
//
template <class Ptr, unsigned bits_, bit_order order_>
class cursor<Ptr, bits_, order_,
    estd::enable_if_t<bits_ != 0 && !detail::v2::cursor_kind::divides_byte<bits_>>>
{
public:
    static constexpr unsigned bits = bits_;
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

    /// Element element_index counted from bit 0 of *base
    static constexpr cursor at(Ptr base, unsigned element_index)
    {
        return cursor(base, element_index * bits_);  // constructor normalizes to byte + bit
    }

    constexpr Ptr byte_ptr() const { return p_; }
    constexpr unsigned bit_offset() const { return bit_; }

    using value_type = detail::v2::default_uint_t<bits_>;

    template <class T = value_type>
    constexpr T peek() const
    {
        static_assert(bits_ <= sizeof(T) * CHAR_BIT, "T is too narrow for bits_");

        return embr::bits::read<T, order_>(p_, bit_, bits_);
    }

    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(T v) const
    {
        embr::bits::write<order_>(p_, bit_, bits_, v);
    }

    /// Moves by n elements of bits_ bits; n may be negative
    constexpr cursor& advance(int n)
    {
        int bytes = 0;
        unsigned bit = 0;

        bit = bit_;
        detail::v2::advance_bits(n * int(bits_), &bytes, &bit);
        p_ += bytes;
        bit_ = uint8_t(bit);
        return *this;
    }

    constexpr cursor& next() { return advance(1); }
    constexpr cursor& prev() { return advance(-1); }
    constexpr cursor& next(unsigned n) { return advance(int(n)); }
    constexpr cursor& prev(unsigned n) { return advance(-int(n)); }

    constexpr cursor& align_byte()
    {
        if(bit_ != 0)   { ++p_; bit_ = 0; }
        return *this;
    }

    template <class T = value_type>
    constexpr T read()
    {
        const T v = peek<T>();

        next();
        return v;
    }

    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> write(T v)
    {
        put(v);
        next();
    }

    // Sets the count elements rightward from here to v, leaving the cursor in place (as gl's cursor fill does)
    template <class T, class P = Ptr>
    detail::v2::when_writable<P> fill(T v, std::size_t count) const
    {
        embr::bits::fill<bits_, order_>(p_, bit_, v, count);
    }
};

} // namespace embr::bits::v2
} // namespace embr::bits
