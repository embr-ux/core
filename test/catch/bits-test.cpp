#include <embr/bits/v2/bits.h>

#include <embr/bits/bits.h>

#include <catch2/catch_all.hpp>

#include <cstdint>
#include <cstring>

namespace bits = embr::bits::v2;
template <unsigned bits>
using detail_default = embr::bits::detail::v2::default_uint_t<bits>;

// Reference: read bit by bit, independent of the implementation
static uint64_t ref_read(const uint8_t* p, unsigned bit, unsigned n)
{
    uint64_t v = 0;

    for(unsigned i = 0; i < n; ++i, ++bit)
        v = (v << 1) | ((p[bit >> 3] >> (7 - (bit & 7))) & 1);

    return v;
}

static void ref_write(uint8_t* p, unsigned bit, unsigned n, uint64_t v)
{
    for(unsigned i = 0; i < n; ++i, ++bit)
    {
        const uint8_t m = uint8_t(1u << (7 - (bit & 7)));

        if((v >> (n - 1 - i)) & 1)   p[bit >> 3] |= m;
        else                        p[bit >> 3] &= uint8_t(~m);
    }
}

static int64_t ref_signed(uint64_t v, unsigned n)
{
    if(n == 0)  return 0;
    if(n < 64 && ((v >> (n - 1)) & 1))   return -int64_t((uint64_t(1) << n) - v);
    return int64_t(v);
}

static const uint8_t pattern[] = {
    0xA5, 0x3C, 0xF0, 0x0F, 0x96, 0x69, 0xC3, 0x5A, 0xE7, 0x1B, 0xD2, 0x84
};

template <class T>
static void check_reads()
{
    constexpr unsigned width = sizeof(T) * 8;

    for(unsigned bit = 0; bit < 16; ++bit)
        for(unsigned n = 0; n <= width; ++n)
        {
            const uint64_t raw = ref_read(pattern, bit, n);
            const T got = bits::read<T>(pattern, bit, n);

            if constexpr(estd::numeric_limits<T>::is_signed)
                REQUIRE(int64_t(got) == ref_signed(raw, n));
            else
                REQUIRE(uint64_t(got) == raw);
        }
}

template <class T>
static void check_writes()
{
    constexpr unsigned width = sizeof(T) * 8;
    const uint8_t fills[] = { 0x00, 0xFF, 0xAA, 0x55 };

    for(uint8_t fill : fills)
        for(unsigned bit = 0; bit < 16; ++bit)
            for(unsigned n = 0; n <= width; ++n)
            {
                uint8_t buf[16], ref[16], orig[16];

                for(unsigned i = 0; i < 16; ++i) buf[i] = ref[i] = orig[i] = fill;

                // Mix of value bits, including high bits above n that must be ignored
                const uint64_t v = 0xD6B4A39281705E6Full ^ (uint64_t(bit) << 40) ^ n;

                bits::write(buf, bit, n, static_cast<T>(v));
                ref_write(ref, bit, n, n == 0 ? 0 : v & (~uint64_t(0) >> (64 - n)));

                for(unsigned i = 0; i < 16; ++i) REQUIRE(buf[i] == ref[i]);

                // Bytes outside the span untouched
                const unsigned first = bit >> 3;
                const unsigned last = n == 0 ? first : (bit + n - 1) >> 3;

                for(unsigned i = 0; i < 16; ++i)
                    if(n == 0 || i < first || i > last)  REQUIRE(buf[i] == orig[i]);
            }
}

TEST_CASE("bits v2: stateless read")
{
    check_reads<uint8_t>();
    check_reads<uint16_t>();
    check_reads<uint32_t>();
    check_reads<uint64_t>();
    check_reads<int8_t>();
    check_reads<int16_t>();
    check_reads<int32_t>();
    check_reads<int64_t>();

    SECTION("known values")
    {
        // pattern: A5 3C = 1010 0101 0011 1100
        REQUIRE(bits::read<uint8_t>(pattern, 0, 8) == 0xA5);
        REQUIRE(bits::read<uint16_t>(pattern, 4, 8) == 0x53);
        REQUIRE(bits::read<uint16_t>(pattern, 4, 12) == 0x53C);
        REQUIRE(bits::read<uint32_t>(pattern, 0, 0) == 0);
        REQUIRE(bits::read<int8_t>(pattern, 0, 8) == int8_t(0xA5));
        REQUIRE(bits::read<int8_t>(pattern, 0, 3) == -3);   // 101
        REQUIRE(bits::read<int16_t>(pattern, 0, 3) == -3);
        REQUIRE(bits::read<int8_t>(pattern, 2, 0) == 0);
    }
    SECTION("signed min/max per width")
    {
        uint8_t buf[4] = {};

        for(unsigned n = 1; n <= 16; ++n)
        {
            for(unsigned i = 0; i < 4; ++i) buf[i] = 0;
            ref_write(buf, 3, n, (uint64_t(1) << (n - 1)));        // 1000...
            REQUIRE(int64_t(bits::read<int32_t>(buf, 3, n)) == -(int64_t(1) << (n - 1)));

            for(unsigned i = 0; i < 4; ++i) buf[i] = 0;
            ref_write(buf, 3, n, (uint64_t(1) << (n - 1)) - 1);    // 0111...
            REQUIRE(int64_t(bits::read<int32_t>(buf, 3, n)) == (int64_t(1) << (n - 1)) - 1);
        }
    }
}

TEST_CASE("bits v2: stateless write")
{
    check_writes<uint8_t>();
    check_writes<uint16_t>();
    check_writes<uint32_t>();
    check_writes<uint64_t>();
    check_writes<int8_t>();
    check_writes<int16_t>();
    check_writes<int32_t>();

    SECTION("signed value writes low bits")
    {
        uint8_t buf[2] = { 0, 0 };

        bits::write(buf, 2, 5, int8_t(-1));
        REQUIRE(ref_read(buf, 2, 5) == 0x1F);
        REQUIRE(ref_read(buf, 0, 2) == 0);
        REQUIRE(ref_read(buf, 7, 9) == 0);
    }
}

TEST_CASE("bits v2: tight buffer")
{
    // Exact-size buffers: ASan catches any access past the last spanned byte

    {
        const uint8_t one[1] = { 0xB4 };
        REQUIRE(bits::read<uint8_t>(one, 0, 8) == 0xB4);
        REQUIRE(bits::read<uint8_t>(one, 2, 6) == 0x34);
        REQUIRE(bits::read<uint8_t>(one, 7, 1) == 0);
        REQUIRE(bits::read<uint8_t>(one, 3, 0) == 0);
    }
    {
        const uint8_t two[2] = { 0xB4, 0x2D };
        REQUIRE(bits::read<uint16_t>(two, 4, 8) == 0x42);
        REQUIRE(bits::read<uint16_t>(two, 1, 15) == 0x342D);
    }
    {
        uint8_t one[1] = { 0x00 };
        bits::write(one, 1, 6, 0x3F);
        REQUIRE(one[0] == 0x7E);
        bits::write(one, 0, 0, 0xFF);
        REQUIRE(one[0] == 0x7E);
    }
    {
        uint8_t two[2] = { 0xFF, 0xFF };
        bits::write(two, 4, 12, 0x000);
        REQUIRE(two[0] == 0xF0);
        REQUIRE(two[1] == 0x00);
    }
}

// constexpr evaluation
constexpr bool constexpr_io()
{
    uint8_t b[4] = { 0xFF, 0xFF, 0xFF, 0xFF };

    bits::write(b, 3, 12, 0xA5Cu);

    return bits::read<uint16_t>(b, 3, 12) == 0xA5C &&
        bits::read<uint8_t>(b, 0, 3) == 0x7 &&
        bits::read<uint8_t>(b, 15, 1) == 1 &&
        bits::read<int8_t>(b, 3, 4) == -6 &&
        bits::read<uint64_t>(b, 1, 30) != 0;
}

static_assert(constexpr_io());

constexpr bool constexpr_cursor()
{
    uint8_t b[8] = {};
    bits::writer<> w(b);

    w.write(5, 0x15);
    w.write(7, int8_t(-3));
    w.align_byte();

    bits::reader<> r(b);

    if(r.template read<uint8_t>(5) != 0x15)   return false;
    if(r.template read<int8_t>(7) != -3)  return false;
    if(r.bit_offset() != 4) return false;

    bits::writer<4> w4(b + 3);

    w4.write(0x9);
    w4.write(0x6);
    w4.prev();

    bits::reader<4> r4 = bits::reader<4>::at(b + 3, 0);

    if(r4.read() != 0x9 || r4.peek() != 0x6) return false;

    bits::writer<12> w12(b + 4);

    w12.write(uint16_t(0xABC));
    w12.write(uint16_t(0x123));

    bits::reader<12> r12(b + 4);

    r12.next();
    r12.advance(-1);

    return r12.template read<uint16_t>() == 0xABC && r12.template read<uint16_t>() == 0x123;
}

static_assert(constexpr_cursor());

TEST_CASE("bits v2: runtime width cursor")
{
    // binfont-style glyph header: adv_w 8, ofs_x 4 signed, ofs_y 4 signed,
    // box_w 5, box_h 6
    uint8_t buf[8] = {};
    bits::writer<> w(buf);

    w.write(8, 0xA3);
    w.write(4, int8_t(-2));
    w.write(4, int8_t(5));
    w.write(5, 17);
    w.write(6, 40);

    REQUIRE(w.byte_ptr() == buf + 3);
    REQUIRE(w.bit_offset() == 3);

    bits::reader<> r(buf);

    REQUIRE(r.is_const);
    REQUIRE(r.template peek<uint8_t>(8) == 0xA3);
    REQUIRE(r.bit_offset() == 0);
    REQUIRE(r.template read<uint8_t>(8) == 0xA3);
    REQUIRE(r.template read<int8_t>(4) == -2);
    REQUIRE(r.template read<int8_t>(4) == 5);
    REQUIRE(r.template read<uint8_t>(5) == 17);
    REQUIRE(r.template read<uint8_t>(6) == 40);
    REQUIRE(r.byte_ptr() == buf + 3);
    REQUIRE(r.bit_offset() == 3);

    SECTION("unnormalized constructor and navigation")
    {
        bits::reader<> r2(buf, 8 + 4);

        REQUIRE(r2.byte_ptr() == buf + 1);
        REQUIRE(r2.bit_offset() == 4);
        REQUIRE(r2.template peek<int8_t>(4) == 5);

        r2.advance(-12);
        REQUIRE(r2.byte_ptr() == buf);
        REQUIRE(r2.bit_offset() == 0);

        r2.next(13);
        REQUIRE(r2.byte_ptr() == buf + 1);
        REQUIRE(r2.bit_offset() == 5);

        r2.prev(6);
        REQUIRE(r2.byte_ptr() == buf);
        REQUIRE(r2.bit_offset() == 7);

        r2.advance(-7);
        REQUIRE(r2.byte_ptr() == buf);
        REQUIRE(r2.bit_offset() == 0);

        r2.align_byte();
        REQUIRE(r2.byte_ptr() == buf);

        r2.next(1).align_byte();
        REQUIRE(r2.byte_ptr() == buf + 1);
        REQUIRE(r2.bit_offset() == 0);
    }
    SECTION("put does not advance, write does")
    {
        bits::writer<> w2(buf + 5);

        w2.put(12, 0xABC);
        REQUIRE(w2.bit_offset() == 0);
        REQUIRE(bits::read<uint16_t>(buf + 5, 0, 12) == 0xABC);

        w2.write(12, 0x123);
        REQUIRE(w2.byte_ptr() == buf + 6);
        REQUIRE(w2.bit_offset() == 4);
        REQUIRE(bits::read<uint16_t>(buf + 5, 0, 12) == 0x123);
    }
}

TEST_CASE("bits v2: const gating")
{
    STATIC_REQUIRE(bits::reader<>::is_const);
    STATIC_REQUIRE(bits::reader<4>::is_const);
    STATIC_REQUIRE(bits::reader<12>::is_const);
    STATIC_REQUIRE(!bits::writer<>::is_const);
    STATIC_REQUIRE(!bits::writer<2>::is_const);
    STATIC_REQUIRE(!bits::writer<3>::is_const);

    STATIC_REQUIRE(sizeof(bits::reader<1>) <= 2 * sizeof(void*));
    STATIC_REQUIRE(sizeof(bits::reader<4>) == sizeof(bits::writer<4>));
}

template <unsigned bits>
static void check_packed()
{
    constexpr unsigned mask = (1u << bits) - 1;
    constexpr unsigned per_byte = 8 / bits;
    uint8_t buf[8];

    for(unsigned i = 0; i < 8; ++i) buf[i] = 0xAA;

    bits::writer<bits> w(buf);

    REQUIRE(w.shift() == 8 - bits);
    REQUIRE(w.bit_offset() == 0);

    for(unsigned i = 0; i < 8 * per_byte; ++i)
        w.write(uint8_t((i * 3 + 1) & mask));

    for(unsigned i = 0; i < 8 * per_byte; ++i)
        REQUIRE(ref_read(buf, i * bits, bits) == ((i * 3 + 1) & mask));

    bits::reader<bits> r = bits::reader<bits>::at(buf, 0);

    for(unsigned i = 0; i < 8 * per_byte; ++i)
    {
        REQUIRE(r.byte_ptr() == buf + i / per_byte);
        REQUIRE(r.bit_offset() == (i % per_byte) * bits);
        REQUIRE(r.read() == ((i * 3 + 1) & mask));
    }

    // Walk backwards across byte boundaries
    r.prev();
    for(unsigned i = 8 * per_byte; i-- > 0;)
    {
        REQUIRE(r.peek() == ((i * 3 + 1) & mask));
        if(i != 0)  r.prev();
    }

    REQUIRE(r.byte_ptr() == buf);
    REQUIRE(r.bit_offset() == 0);

    r.advance(int(3 * per_byte + 1));
    REQUIRE(bits::reader<bits>::at(buf, 3 * per_byte + 1).byte_ptr() == r.byte_ptr());
    REQUIRE(r.peek() == (((3 * per_byte + 1) * 3 + 1) & mask));

    r.advance(-int(2 * per_byte + 3));
    {
        const unsigned i = 3 * per_byte + 1 - (2 * per_byte + 3);
        REQUIRE(r.byte_ptr() == buf + i / per_byte);
        REQUIRE(r.bit_offset() == (i % per_byte) * bits);
        REQUIRE(r.peek() == ((i * 3 + 1) & mask));
    }

    r.next(5);
    r.prev(5);

    // put leaves neighbours alone
    bits::writer<bits> p = bits::writer<bits>::at(buf, 5);

    p.put(0);
    REQUIRE(ref_read(buf, 5 * bits, bits) == 0);
    REQUIRE(ref_read(buf, 4 * bits, bits) == ((4 * 3 + 1) & mask));
    REQUIRE(ref_read(buf, 6 * bits, bits) == ((6 * 3 + 1) & mask));
    REQUIRE(p.peek() == 0);

    // Element 5 sits in byte 5 * bits / 8; aligning moves to the next byte
    // unless it is already leftmost in its byte
    const uint8_t* aligned = buf + (5 * bits) / 8 + ((5 % per_byte) != 0);

    p.align_byte();
    REQUIRE(p.bit_offset() == 0);
    REQUIRE(p.byte_ptr() == aligned);

    p.align_byte();
    REQUIRE(p.byte_ptr() == aligned);
}

TEST_CASE("bits v2: fixed byte-dividing cursor")
{
    check_packed<1>();
    check_packed<2>();
    check_packed<4>();

    SECTION("signed peek")
    {
        const uint8_t b[1] = { 0b1101'0010 };
        bits::reader<2> r(b);

        REQUIRE(r.template peek<int8_t>() == -1);
        r.next();
        REQUIRE(r.template peek<int8_t>() == 1);
        r.next();
        REQUIRE(r.template peek<int8_t>() == 0);
        r.next();
        REQUIRE(r.template peek<int8_t>() == -2);

        bits::reader<1> r1(b, 0);   // rightmost bit, 0
        REQUIRE(r1.template peek<int8_t>() == 0);
    }
}

template <unsigned bits>
static void check_straddle()
{
    constexpr uint32_t mask = (1u << bits) - 1;
    constexpr unsigned count = 32;
    uint8_t buf[(count * bits) / 8 + 2];
    uint8_t ref[sizeof(buf)];

    for(unsigned i = 0; i < sizeof(buf); ++i) buf[i] = ref[i] = 0x5A;

    bits::writer<bits> w(buf);

    for(unsigned i = 0; i < count; ++i)
    {
        const uint32_t v = (i * 0x9E37 + 0x2B5) & mask;

        w.write(v);
        ref_write(ref, i * bits, bits, v);
    }

    for(unsigned i = 0; i < sizeof(buf); ++i) REQUIRE(buf[i] == ref[i]);

    bits::reader<bits> r(buf);

    for(unsigned i = 0; i < count; ++i)
    {
        const bits::reader<bits> a = bits::reader<bits>::at(buf, i);

        REQUIRE(a.byte_ptr() == r.byte_ptr());
        REQUIRE(a.bit_offset() == r.bit_offset());
        REQUIRE(r.bit_offset() == (i * bits) % 8);
        REQUIRE(r.template peek<uint16_t>() == ((i * 0x9E37 + 0x2B5) & mask));
        REQUIRE(r.template read<uint16_t>() == ((i * 0x9E37 + 0x2B5) & mask));
    }

    for(unsigned i = count; i-- > 0;)
    {
        r.prev();
        REQUIRE(r.template peek<uint16_t>() == ((i * 0x9E37 + 0x2B5) & mask));
    }

    r.next(20);
    REQUIRE(r.template peek<uint16_t>() == ((20 * 0x9E37 + 0x2B5) & mask));
    r.advance(-13);
    REQUIRE(r.template peek<uint16_t>() == ((7 * 0x9E37 + 0x2B5) & mask));
    r.prev(7);
    REQUIRE(r.byte_ptr() == buf);
    REQUIRE(r.bit_offset() == 0);
}

TEST_CASE("bits v2: fixed straddling cursor")
{
    check_straddle<3>();     // 3-bpp glyph levels
    check_straddle<6>();
    check_straddle<12>();    // RGB444 packed pixels

    SECTION("RGB444 round trip")
    {
        const uint16_t pixels[] = { 0xF00, 0x0F0, 0x00F, 0xFFF, 0x123, 0xABC, 0x000, 0x842 };
        uint8_t buf[12] = {};
        bits::writer<12> w(buf);

        for(uint16_t p : pixels) w.write(p);

        bits::reader<12> r(buf);

        for(uint16_t p : pixels) REQUIRE(r.template read<uint16_t>() == p);
    }
    SECTION("3-bpp signed levels")
    {
        uint8_t buf[3] = {};
        bits::writer<3> w(buf);

        w.write(int8_t(-4));
        w.write(int8_t(3));
        w.write(int8_t(-1));

        bits::reader<3> r(buf);

        REQUIRE(r.template read<int8_t>() == -4);
        REQUIRE(r.template read<int8_t>() == 3);
        REQUIRE(r.template read<int8_t>() == -1);
    }
    SECTION("align_byte")
    {
        uint8_t buf[4] = {};
        bits::reader<3> r(buf);

        r.align_byte();
        REQUIRE(r.byte_ptr() == buf);

        r.next().align_byte();
        REQUIRE(r.byte_ptr() == buf + 1);
        REQUIRE(r.bit_offset() == 0);
    }
}

TEST_CASE("bits v2: straddling cursor default value type")
{
    SECTION("12-bit defaults to uint16_t")
    {
        uint8_t buf[6] = {};
        bits::writer<12> w(buf);

        w.write(uint16_t(0xABC));
        w.write(uint16_t(0xF01));
        w.write(uint16_t(0x800));

        bits::reader<12> c(buf);

        STATIC_REQUIRE(estd::is_same<decltype(c.peek()), uint16_t>::value);
        STATIC_REQUIRE(estd::is_same<decltype(c.read()), uint16_t>::value);
        STATIC_REQUIRE(estd::is_same<bits::reader<12>::value_type, uint16_t>::value);

        REQUIRE(c.peek() == 0xABC);
        REQUIRE(c.read() == 0xABC);
        REQUIRE(c.read() == 0xF01);
        REQUIRE(c.peek() == 0x800);
    }
    SECTION("16-bit defaults to uint16_t")
    {
        uint8_t buf[6] = {};
        bits::writer<16> w(buf);

        w.write(uint16_t(0xBEEF));
        w.write(uint16_t(0x8001));

        bits::reader<16> c(buf);

        STATIC_REQUIRE(estd::is_same<decltype(c.peek()), uint16_t>::value);
        STATIC_REQUIRE(estd::is_same<decltype(c.read()), uint16_t>::value);

        REQUIRE(c.peek() == 0xBEEF);
        REQUIRE(c.read() == 0xBEEF);
        REQUIRE(c.read() == 0x8001);
    }
    SECTION("24-bit and 32-bit default to uint32_t")
    {
        uint8_t buf[12] = {};
        bits::writer<24> w(buf);

        w.write(uint32_t(0xABCDEF));
        w.write(uint32_t(0x800001));

        bits::reader<24> c(buf);

        STATIC_REQUIRE(estd::is_same<decltype(c.peek()), uint32_t>::value);
        STATIC_REQUIRE(estd::is_same<decltype(c.read()), uint32_t>::value);
        REQUIRE(c.peek() == 0xABCDEF);
        REQUIRE(c.read() == 0xABCDEF);
        REQUIRE(c.read() == 0x800001);

        bits::writer<32> w32(buf + 6);

        w32.write(uint32_t(0xDEADBEEF));

        bits::reader<32> c32(buf + 6);

        STATIC_REQUIRE(estd::is_same<decltype(c32.peek()), uint32_t>::value);
        REQUIRE(c32.read() == 0xDEADBEEF);
    }
    SECTION("3-bit still defaults to uint8_t")
    {
        STATIC_REQUIRE(estd::is_same<bits::reader<3>::value_type, uint8_t>::value);
        STATIC_REQUIRE(estd::is_same<detail_default<3>, uint8_t>::value);
        STATIC_REQUIRE(estd::is_same<detail_default<64>, uint64_t>::value);
    }
}

TEST_CASE("bits v2: byte-dividing signed peek into wider T")
{
    SECTION("4-bit")
    {
        // 1110 1000: -2, -8
        const uint8_t b[1] = { 0xE8 };
        bits::reader<4> c(b);

        REQUIRE(c.template peek<int16_t>() == -2);
        REQUIRE(c.template peek<int32_t>() == -2);
        REQUIRE(c.template peek<int64_t>() == -2);
        REQUIRE(c.template peek<int8_t>() == -2);

        c.next();
        REQUIRE(c.template peek<int16_t>() == -8);
        REQUIRE(c.template peek<int32_t>() == -8);
        REQUIRE(c.template read<int32_t>() == -8);
    }
    SECTION("2-bit")
    {
        // 11 10 01 00: -1, -2, 1, 0
        const uint8_t b[1] = { 0xE4 };
        bits::reader<2> c(b);

        REQUIRE(c.template peek<int16_t>() == -1);
        REQUIRE(c.template peek<int32_t>() == -1);
        c.next();
        REQUIRE(c.template peek<int16_t>() == -2);
        REQUIRE(c.template read<int32_t>() == -2);
        REQUIRE(c.template peek<int16_t>() == 1);
        c.next();
        REQUIRE(c.template peek<int32_t>() == 0);
    }
    SECTION("1-bit")
    {
        const uint8_t b[1] = { 0x80 };
        bits::reader<1> c(b);

        REQUIRE(c.template peek<int16_t>() == -1);
        REQUIRE(c.template peek<int32_t>() == -1);
    }
}

// Model for fills: set count elements starting at element index, bit by bit
static void ref_fill(uint8_t* p, unsigned bit_off, unsigned bits, uint64_t v, std::size_t count)
{
    for(std::size_t i = 0; i < count; ++i)
        ref_write(p, bit_off + unsigned(i) * bits, bits, v & (bits >= 64 ? ~uint64_t(0) : (uint64_t(1) << bits) - 1));
}

template <unsigned bits>
static void check_fill_width()
{
    const uint64_t values[] = {
        0, ~uint64_t(0), 0x5555555555555555ull, 0xAAAAAAAAAAAAAAAAull,
        0x123456789ABCDEFull, 0xFFF, 0x321
    };
    const std::size_t counts[] = { 0, 1, 2, 3, 5, 8, 13, 40, 100, 257 };

    for(uint64_t raw : values)
    for(std::size_t count : counts)
    for(unsigned start = 0; start < 16; ++start)
    {
        constexpr std::size_t N = 1024;
        uint8_t buf[N + 2], ref[N + 2];

        for(std::size_t i = 0; i < N + 2; ++i) buf[i] = ref[i] = uint8_t(0xC3 ^ i);

        uint8_t* b = buf + 1;  // canary bytes on both sides
        uint8_t* r = ref + 1;
        const unsigned bit_off = start * bits % 8 + (start % 3) * 8;

        bits::fill<bits>(b, bit_off, raw, count);
        ref_fill(r, bit_off, bits, raw, count);

        for(std::size_t i = 0; i < N + 2; ++i)
        {
            if(buf[i] != ref[i])
            {
                INFO("bits " << bits << " value " << raw << " count " << count << " bit_off " << bit_off << " byte " << i);
                REQUIRE(buf[i] == ref[i]);
            }
        }
    }
}

TEST_CASE("bits v2: span fill")
{
    check_fill_width<1>();
    check_fill_width<2>();
    check_fill_width<3>();
    check_fill_width<4>();
    check_fill_width<5>();
    check_fill_width<6>();
    check_fill_width<8>();
    check_fill_width<12>();
    check_fill_width<16>();
    check_fill_width<24>();

    SECTION("signed values use low bits")
    {
        uint8_t buf[16] = {}, ref[16] = {};

        bits::fill<12>(buf, 4, int16_t(-1), 7);
        ref_fill(ref, 4, 12, 0xFFF, 7);
        for(int i = 0; i < 16; ++i) REQUIRE(buf[i] == ref[i]);

        bits::fill<4>(buf, 2, int8_t(-2), 9);
        ref_fill(ref, 2, 4, 0xE, 9);
        for(int i = 0; i < 16; ++i) REQUIRE(buf[i] == ref[i]);
    }
    SECTION("cursor fill leaves the cursor in place")
    {
        uint8_t buf[64] = {};

        bits::writer<12> w = bits::writer<12>::at(buf, 1);
        const uint8_t* before_p = w.byte_ptr();
        const unsigned before_bit = w.bit_offset();

        w.fill(uint16_t(0xABC), 30);

        REQUIRE(w.byte_ptr() == before_p);
        REQUIRE(w.bit_offset() == before_bit);

        bits::reader<12> r = bits::reader<12>::at(buf, 0);
        REQUIRE(r.read<uint16_t>() == 0);
        for(int i = 0; i < 30; ++i) REQUIRE(r.read<uint16_t>() == 0xABC);
        REQUIRE(r.read<uint16_t>() == 0);

        bits::writer<4> w4 = bits::writer<4>::at(buf + 50, 3);
        w4.fill(0x9, 20);
        REQUIRE(w4.byte_ptr() == buf + 51);
        REQUIRE(w4.shift() == 0);

        bits::reader<4> q = bits::reader<4>::at(buf + 50, 2);
        REQUIRE(q.read() == 0);
        for(int i = 0; i < 20; ++i) REQUIRE(q.read() == 0x9);
        REQUIRE(q.read() == 0);

        const bits::writer<2> cw(buf + 60);
        cw.fill(0x3, 4);  // const cursor, writable storage
        REQUIRE(buf[60] == 0xFF);
    }
    SECTION("exact end of buffer")
    {
        // 5 twelve-bit elements from bit 4: bits 4..64, exactly 8 bytes
        uint8_t buf[8];
        std::memset(buf, 0, sizeof(buf));

        bits::fill<12>(buf, 4, 0xFFF, 5);
        REQUIRE(buf[0] == 0x0F);
        for(int i = 1; i < 8; ++i) REQUIRE(buf[i] == 0xFF);
    }
}

TEST_CASE("bits v2: two byte fast path")
{
    for(unsigned bit = 0; bit < 16; ++bit)
    for(unsigned n = 0; n <= 24; ++n)
    {
        const uint8_t src[8] = { 0xA5, 0x3C, 0xF0, 0x0F, 0x96, 0x69, 0xC3, 0x5A };

        REQUIRE(bits::read<uint32_t>(src, bit, n) == uint32_t(ref_read(src, bit, n)));
        REQUIRE(int64_t(bits::read<int32_t>(src, bit, n)) == ref_signed(ref_read(src, bit, n), n));

        uint8_t buf[8], ref[8];
        for(int i = 0; i < 8; ++i) buf[i] = ref[i] = 0x5A;

        bits::write(buf, bit, n, 0xB4D2E6Fu);
        ref_write(ref, bit, n, n == 0 ? 0 : 0xB4D2E6Fu & (~uint64_t(0) >> (64 - n)));
        for(int i = 0; i < 8; ++i) REQUIRE(buf[i] == ref[i]);
    }

    SECTION("exact buffer ends")
    {
        const uint8_t one[1] = { 0xB4 };
        REQUIRE(bits::read<uint8_t>(one, 0, 8) == 0xB4);
        REQUIRE(bits::read<uint8_t>(one, 3, 5) == 0x14);

        const uint8_t two[2] = { 0xB4, 0x2D };
        REQUIRE(bits::read<uint16_t>(two, 0, 16) == 0xB42D);
        REQUIRE(bits::read<uint16_t>(two, 4, 12) == 0x42D);   // rgb444-like
        REQUIRE(bits::read<uint16_t>(two, 7, 9) == 0x02D);

        uint8_t w2[2] = { 0, 0 };
        bits::write(w2, 4, 12, 0xABC);
        REQUIRE(w2[0] == 0x0A);
        REQUIRE(w2[1] == 0xBC);

        uint8_t w1[1] = { 0xFF };
        bits::write(w1, 2, 6, 0);
        REQUIRE(w1[0] == 0xC0);
    }
}


TEST_CASE("lsb")
{
    const uint8_t one[1] = { 0x21 };

    //REQUIRE(bits::read<uint16_t, bits::bit_order::lsb>(one, 7, 8) == 0x21);
    REQUIRE(bits::read<uint16_t, bits::bit_order::lsb>(one, 7, 4) == 1);

    const uint8_t two[2] = { 0xB4, 0x2D };

    //REQUIRE(bits::read<uint16_t, bits::bit_order::lsb>(two, 7, 16) == 0xB42D);
}