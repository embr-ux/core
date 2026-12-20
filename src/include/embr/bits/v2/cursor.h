#pragma once

#include "io.h"

#include <estd/limits.h>
#include <estd/type_traits.h>

#include <climits>

namespace embr::bits {
namespace detail {
inline namespace v2 {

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

    if(r < 0)   { r += 8; --b; }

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

namespace embr::bits {
inline namespace v2 {

//
// Runtime width: any n, fields may straddle bytes
//
template <class Ptr, bit_order Order>
class cursor<Ptr, 0, Order>
{
public:
    static constexpr unsigned bits = 0;
    static constexpr bit_order order = Order;
    static constexpr bool is_const = detail::v2::pointer_is_const<Ptr>;

    using pointer = Ptr;

private:
    Ptr p_;
    uint8_t bit_;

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
    constexpr T peek(unsigned n) const { return embr::bits::read<T, Order>(p_, bit_, n); }

    /// Writes the low n bits of v without moving
    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(unsigned n, T v) const
    {
        embr::bits::write<Order>(p_, bit_, n, v);
    }

    /// Moves by n bits; n may be negative
    constexpr cursor& advance(int n)
    {
        int bytes = 0;
        unsigned bit = 0;

        bit = bit_;
        detail::v2::advance_bits(n, bytes, bit);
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

//
// Fixed width dividing a byte (1, 2, 4): one byte, one shift, branchless
// access.  Same layout as gl::views::cursor for LAYOUT_SUB_BYTE
//
template <class Ptr, unsigned Bits, bit_order Order>
class cursor<Ptr, Bits, Order, estd::enable_if_t<detail::v2::cursor_kind::divides_byte<Bits>>>
{
public:
    static constexpr unsigned bits = Bits;
    static constexpr bit_order order = Order;
    static constexpr bool is_const = detail::v2::pointer_is_const<Ptr>;

    using pointer = Ptr;

private:
    static constexpr unsigned per_byte = CHAR_BIT / Bits;
    static constexpr unsigned mask = (1u << Bits) - 1;
    // Shift of the leftmost element in a byte; the rightmost is 0
    static constexpr unsigned left_shift = CHAR_BIT - Bits;

    Ptr p_;
    uint8_t shift_;

public:
    /// Starts at the leftmost element of *p
    constexpr explicit cursor(Ptr p) : p_{p}, shift_{uint8_t(left_shift)} {}

    /// @param shift of the element within *p: left_shift for the leftmost, 0 for the rightmost
    constexpr cursor(Ptr p, unsigned shift) : p_{p}, shift_{uint8_t(shift)} {}

    /// Element element_index counted from the leftmost element of *base
    static constexpr cursor at(Ptr base, unsigned element_index)
    {
        return cursor(base + element_index / per_byte,
            left_shift - (element_index % per_byte) * Bits);
    }

    constexpr Ptr byte_ptr() const { return p_; }
    constexpr unsigned shift() const { return shift_; }
    constexpr unsigned bit_offset() const { return left_shift - shift_; }

    /// Reads this element without moving
    template <class T = uint8_t>
    constexpr T peek() const
    {
        static_assert(detail::v2::is_bit_integer<T>,
            "T must be an integer type other than bool");
        static_assert(Bits <= sizeof(T) * CHAR_BIT, "T is too narrow for Bits");

        return detail::v2::convert<T>(uint8_t((*p_ >> shift_) & mask), Bits);
    }

    /// Writes the low bits of v to this element without moving
    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(T v) const
    {
        static_assert(detail::v2::is_bit_integer<T>,
            "T must be an integer type other than bool");

        const uint8_t m = uint8_t(mask << shift_);

        *p_ = uint8_t((*p_ & ~m) | ((unsigned(uint8_t(v)) & mask) << shift_));
    }

    constexpr cursor& next()
    {
        if(shift_ == 0) { ++p_; shift_ = uint8_t(left_shift); }
        else            shift_ = uint8_t(shift_ - Bits);
        return *this;
    }

    constexpr cursor& prev()
    {
        if(shift_ == left_shift)    { --p_; shift_ = 0; }
        else                        shift_ = uint8_t(shift_ + Bits);
        return *this;
    }

    /// Moves by n elements; n may be negative.  One floor division of the
    /// element offset from this byte's leftmost element picks byte and slot
    constexpr cursor& advance(int n)
    {
        const int element = int((left_shift - shift_) / Bits) + n;
        int bytes = element / int(per_byte);
        int slot = element % int(per_byte);

        if(slot < 0)    { slot += int(per_byte); --bytes; }

        p_ += bytes;
        shift_ = uint8_t(left_shift - unsigned(slot) * Bits);
        return *this;
    }

    constexpr cursor& next(unsigned n) { return advance(int(n)); }
    constexpr cursor& prev(unsigned n) { return advance(-int(n)); }

    /// Moves forward to the leftmost element of the next byte, if not already there
    constexpr cursor& align_byte()
    {
        if(shift_ != left_shift)    { ++p_; shift_ = uint8_t(left_shift); }
        return *this;
    }

    template <class T = uint8_t>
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
};

//
// Fixed width not dividing a byte (3, 6, 12, ...): elements may straddle bytes
//
template <class Ptr, unsigned Bits, bit_order Order>
class cursor<Ptr, Bits, Order,
    estd::enable_if_t<Bits != 0 && !detail::v2::cursor_kind::divides_byte<Bits>>>
{
public:
    static constexpr unsigned bits = Bits;
    static constexpr bit_order order = Order;
    static constexpr bool is_const = detail::v2::pointer_is_const<Ptr>;

    using pointer = Ptr;

private:
    Ptr p_;
    uint8_t bit_;

public:
    /// bit may be any offset from p; it is normalized to p + bit / 8, bit % 8
    constexpr explicit cursor(Ptr p, unsigned bit = 0) :
        p_{p + (bit >> 3)},
        bit_{uint8_t(bit & 7)}
    {}

    /// Element element_index counted from bit 0 of *base
    static constexpr cursor at(Ptr base, unsigned element_index)
    {
        return cursor(base, element_index * Bits);
    }

    constexpr Ptr byte_ptr() const { return p_; }
    constexpr unsigned bit_offset() const { return bit_; }

    using value_type = detail::v2::default_uint_t<Bits>;

    template <class T = value_type>
    constexpr T peek() const
    {
        static_assert(Bits <= sizeof(T) * CHAR_BIT, "T is too narrow for Bits");

        return embr::bits::read<T, Order>(p_, bit_, Bits);
    }

    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(T v) const
    {
        embr::bits::write<Order>(p_, bit_, Bits, v);
    }

    /// Moves by n elements of Bits bits; n may be negative
    constexpr cursor& advance(int n)
    {
        int bytes = 0;
        unsigned bit = 0;

        bit = bit_;
        detail::v2::advance_bits(n * int(Bits), bytes, bit);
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
};

} // namespace embr::bits::v2
} // namespace embr::bits
