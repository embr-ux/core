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
// Fixed width dividing a byte (1, 2, 4): one byte, one shift, branchless
// access.  Same layout as gl::views::cursor for LAYOUT_SUB_BYTE
//
template <class Ptr, unsigned bits_, bit_order order_>
class cursor<Ptr, bits_, order_, estd::enable_if_t<detail::v2::cursor_kind::divides_byte<bits_>>>
{
public:
    static constexpr unsigned bits = bits_;
    static constexpr bit_order order = order_;
    static constexpr bool is_const = detail::v2::pointer_is_const<Ptr>;

    using pointer = Ptr;

private:
    static constexpr unsigned per_byte = CHAR_BIT / bits_;
    static constexpr unsigned mask = (1u << bits_) - 1;
    // Shift of the leftmost element in a byte; the rightmost is 0
    static constexpr unsigned left_shift = CHAR_BIT - bits_;

    Ptr p_;
    uint8_t shift_;  // right shift of this element within *p_: left_shift, ..., 0

public:
    /// Starts at the leftmost element of *p
    constexpr explicit cursor(Ptr p) : p_{p}, shift_{uint8_t(left_shift)} {}

    /// @param shift of the element within *p: left_shift for the leftmost, 0 for the rightmost
    constexpr cursor(Ptr p, unsigned shift) : p_{p}, shift_{uint8_t(shift)} {}

    /// Element element_index counted from the leftmost element of *base
    static constexpr cursor at(Ptr base, unsigned element_index)
    {
        return cursor(base + element_index / per_byte,
            left_shift - (element_index % per_byte) * bits_);
    }

    constexpr Ptr byte_ptr() const { return p_; }
    constexpr unsigned shift() const { return shift_; }
    constexpr unsigned bit_offset() const { return left_shift - shift_; }

    /// Reads this element without moving
    template <class T = uint8_t>
    constexpr T peek() const
    {
        static_assert(detail::v2::is_integer<T>,
            "T must be an integer type other than bool");
        static_assert(bits_ <= sizeof(T) * CHAR_BIT, "T is too narrow for bits_");

        return detail::v2::convert<T>(uint8_t((*p_ >> shift_) & mask), bits_);
    }

    /// Writes the low bits of v to this element without moving
    template <class T, class P = Ptr>
    constexpr detail::v2::when_writable<P> put(T v) const
    {
        static_assert(detail::v2::is_integer<T>,
            "T must be an integer type other than bool");

        const uint8_t m = uint8_t(mask << shift_);

        *p_ = uint8_t((*p_ & ~m) | ((unsigned(uint8_t(v)) & mask) << shift_));
    }

    constexpr cursor& next()
    {
        if(shift_ == 0) { ++p_; shift_ = uint8_t(left_shift); }
        else            shift_ = uint8_t(shift_ - bits_);
        return *this;
    }

    constexpr cursor& prev()
    {
        if(shift_ == left_shift)    { --p_; shift_ = 0; }
        else                        shift_ = uint8_t(shift_ + bits_);
        return *this;
    }

    /// Moves by n elements; n may be negative.  One floor division of the
    /// element offset from this byte's leftmost element picks byte and slot
    constexpr cursor& advance(int n)
    {
        const int element = int((left_shift - shift_) / bits_) + n;
        // per_byte is 2, 4 or 8: floor division as a shift, floor remainder as a mask
        constexpr unsigned byte_shift = per_byte == 8 ? 3 : per_byte == 4 ? 2 : 1;
        const int bytes = element >> byte_shift;
        const unsigned slot = unsigned(element) & (per_byte - 1);

        p_ += bytes;
        shift_ = uint8_t(left_shift - slot * bits_);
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

    // Sets the count elements rightward from here to v, leaving the cursor in place (as gl's cursor fill does)
    template <class T, class P = Ptr>
    detail::v2::when_writable<P> fill(T v, std::size_t count) const
    {
        embr::bits::fill<bits_, order_>(p_, left_shift - shift_, v, count);
    }
};

} // namespace embr::bits::v2
} // namespace embr::bits
