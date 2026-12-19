#include <embr/ux/text/utf8.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux::text;

TEST_CASE("text: utf8")
{
    SECTION("ascii")
    {
        const char* s = "Az";

        REQUIRE(next_codepoint(&s) == 'A');
        REQUIRE(next_codepoint(&s) == 'z');
        REQUIRE(*s == 0);
    }
    SECTION("multibyte")
    {
        // U+00E9, U+20AC, U+1F600
        const char* s = "\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";

        REQUIRE(next_codepoint(&s) == 0xE9);
        REQUIRE(next_codepoint(&s) == 0x20AC);
        REQUIRE(next_codepoint(&s) == 0x1F600);
        REQUIRE(*s == 0);
    }
    SECTION("uint16_t")
    {
        const char* const start = "\xE2\x82\xAC\xF0\x9F\x98\x80Z";
        const char* s = start;

        REQUIRE(next_codepoint<uint16_t>(&s) == 0x20AC);
        // 4 byte sequence is consumed whole as one U+FFFD
        REQUIRE(next_codepoint<uint16_t>(&s) == 0xFFFD);
        REQUIRE(s == start + 7);
        REQUIRE(next_codepoint<uint16_t>(&s) == 'Z');
        REQUIRE(*s == 0);

        // A bad continuation still resyncs one byte at a time
        const char* t = "\xF0\x9F" "A";

        REQUIRE(next_codepoint<uint16_t>(&t) == 0xFFFD);
        REQUIRE(next_codepoint<uint16_t>(&t) == 0xFFFD);
        REQUIRE(next_codepoint<uint16_t>(&t) == 'A');
        REQUIRE(*t == 0);
    }
    SECTION("malformed")
    {
        // Stray continuation, invalid lead, truncated sequence before ASCII
        const char* s = "\x80\xFF\xE2\x82" "A";

        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 'A');
        REQUIRE(*s == 0);
    }
    SECTION("truncated at terminator")
    {
        // Byte after the NUL would complete the sequence if it were read
        const char buf[] = { '\xF0', '\x9F', '\x98', '\0', '\x80' };
        const char* s = buf;

        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(s == buf + 3);
    }
}

TEST_CASE("text: utf8 bounded")
{
    SECTION("ascii and multibyte, no NUL")
    {
        // Not NUL-terminated; byte past end would be read if unbounded
        const char buf[] = { 'A', '\xC3', '\xA9', '\xE2', '\x82', '\xAC',
            '\xF0', '\x9F', '\x98', '\x80', 'Z' };
        const char* s = buf;
        const char* const end = buf + 10;

        REQUIRE(next_codepoint(&s, end) == 'A');
        REQUIRE(next_codepoint(&s, end) == 0xE9);
        REQUIRE(next_codepoint(&s, end) == 0x20AC);
        REQUIRE(next_codepoint(&s, end) == 0x1F600);
        REQUIRE(s == end);
    }
    SECTION("truncated 2-byte at end")
    {
        // Continuation past end would complete U+00E9
        const char buf[] = { '\xC3', '\xA9' };
        const char* s = buf;
        const char* const end = buf + 1;

        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(s == end);
    }
    SECTION("truncated 3-byte at end")
    {
        const char buf[] = { '\xE2', '\x82', '\xAC' };

        for(int n = 1; n <= 2; ++n)
        {
            const char* s = buf;
            const char* const end = buf + n;

            for(int i = 0; i < n; ++i)
            {
                REQUIRE(next_codepoint(&s, end) == 0xFFFD);
                REQUIRE(s == buf + i + 1);
            }
            REQUIRE(s == end);
        }
    }
    SECTION("truncated 4-byte at end")
    {
        const char buf[] = { '\xF0', '\x9F', '\x98', '\x80' };

        for(int n = 1; n <= 3; ++n)
        {
            const char* s = buf;
            const char* const end = buf + n;

            for(int i = 0; i < n; ++i)
            {
                REQUIRE(next_codepoint(&s, end) == 0xFFFD);
                REQUIRE(s == buf + i + 1);
            }
            REQUIRE(s == end);
        }
    }
    SECTION("stops at end, not at NUL")
    {
        // Embedded NUL is a codepoint when bounded
        const char buf[] = { 'A', '\0', 'B' };
        const char* s = buf;
        const char* const end = buf + 3;

        REQUIRE(next_codepoint(&s, end) == 'A');
        REQUIRE(next_codepoint(&s, end) == 0);
        REQUIRE(next_codepoint(&s, end) == 'B');
        REQUIRE(s == end);
    }
    SECTION("malformed")
    {
        const char buf[] = { '\x80', '\xFF', '\xE2', '\x82', 'A', '\xC3', 'Z' };
        const char* s = buf;
        const char* const end = buf + sizeof(buf);

        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(next_codepoint(&s, end) == 'A');
        // Bad continuation resyncs one byte at a time
        REQUIRE(next_codepoint(&s, end) == 0xFFFD);
        REQUIRE(next_codepoint(&s, end) == 'Z');
        REQUIRE(s == end);
    }
    SECTION("uint16_t")
    {
        const char buf[] = { '\xE2', '\x82', '\xAC', '\xF0', '\x9F', '\x98', '\x80', 'Z' };
        const char* s = buf;
        const char* const end = buf + sizeof(buf);

        REQUIRE(next_codepoint<uint16_t>(&s, end) == 0x20AC);
        REQUIRE(next_codepoint<uint16_t>(&s, end) == 0xFFFD);
        REQUIRE(s == buf + 7);
        REQUIRE(next_codepoint<uint16_t>(&s, end) == 'Z');

        // 4-byte sequence cut by end resyncs one byte at a time
        s = buf + 3;
        const char* const cut = buf + 6;

        REQUIRE(next_codepoint<uint16_t>(&s, cut) == 0xFFFD);
        REQUIRE(s == buf + 4);
    }
    SECTION("unbounded still stops at NUL")
    {
        const char buf[] = { '\xF0', '\x9F', '\x98', '\0', '\x80' };
        const char* s = buf;

        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(next_codepoint(&s) == 0xFFFD);
        REQUIRE(s == buf + 3);
    }
}

#include <estd/string_view.h>

#include <string>

namespace {

// Minimal forward iterator: only *, ++, == and !=
struct fwd_it
{
    const char* p;

    constexpr char operator*() const { return *p; }
    constexpr fwd_it& operator++() { ++p; return *this; }
    constexpr bool operator==(fwd_it o) const { return p == o.p; }
    constexpr bool operator!=(fwd_it o) const { return p != o.p; }
};

constexpr uint32_t decode(const char* s)
{
    return next_codepoint(&s);
}

constexpr uint32_t decode(const char* s, const char* end)
{
    return next_codepoint(&s, end);
}

constexpr bool constexpr_decode()
{
    const char* s = "A\xC3\xA9\xE2\x82\xAC\xF0\x9F\x98\x80";

    if(next_codepoint(&s) != 'A')       return false;
    if(next_codepoint(&s) != 0xE9)      return false;
    if(next_codepoint(&s) != 0x20AC)    return false;
    if(next_codepoint(&s) != 0x1F600)   return false;
    if(*s != 0)                         return false;

    // Truncated 3-byte sequence at end, bounded
    const char buf[] = { '\xE2', '\x82', '\xAC' };
    const char* t = buf;
    fwd_it f{ buf };
    fwd_it fend{ buf + 2 };

    if(next_codepoint(&t, buf + 2) != 0xFFFD || t != buf + 1)    return false;
    if(next_codepoint(&f, fend) != 0xFFFD || f != fwd_it{ buf + 1 })  return false;

    return decode("\xF0\x9F\x98\x80") == 0x1F600 &&
        decode(buf, buf + 3) == 0x20AC;
}

static_assert(constexpr_decode(), "next_codepoint is constexpr");

}

TEST_CASE("text: utf8 iterators")
{
    SECTION("constexpr")
    {
        constexpr uint32_t euro = decode("\xE2\x82\xAC");

        STATIC_REQUIRE(euro == 0x20AC);
        STATIC_REQUIRE(decode("\xC3") == 0xFFFD);
    }
    SECTION("forward iterator")
    {
        const char buf[] = { 'A', '\xC3', '\xA9', '\xE2', '\x82', '\xAC',
            '\xF0', '\x9F', '\x98', '\x80', '\xE2', '\x82' };
        fwd_it it{ buf };
        const fwd_it end{ buf + sizeof(buf) };

        REQUIRE(next_codepoint(&it) == 'A');
        REQUIRE(next_codepoint(&it, end) == 0xE9);
        REQUIRE(next_codepoint(&it, end) == 0x20AC);
        REQUIRE(next_codepoint<uint16_t>(&it, end) == 0xFFFD);
        REQUIRE(it == fwd_it{ buf + 10 });
        // Truncated at end, one byte at a time
        REQUIRE(next_codepoint(&it, end) == 0xFFFD);
        REQUIRE(next_codepoint(&it, end) == 0xFFFD);
        REQUIRE(it == end);
    }
    SECTION("const uint8_t*")
    {
        const uint8_t buf[] = { 0xC3, 0xA9, 0xF0, 0x9F, 0x98, 0x80, 0xFF };
        const uint8_t* s = buf;

        REQUIRE(next_codepoint(&s, buf + sizeof(buf)) == 0xE9);
        REQUIRE(next_codepoint(&s, buf + sizeof(buf)) == 0x1F600);
        REQUIRE(next_codepoint(&s, buf + sizeof(buf)) == 0xFFFD);
        REQUIRE(s == buf + sizeof(buf));
    }
    SECTION("estd::string_view::iterator and std::string::const_iterator")
    {
        const estd::string_view sv("\xE2\x82\xACZ");
        estd::string_view::const_iterator v = sv.begin();

        REQUIRE(next_codepoint(&v, sv.end()) == 0x20AC);
        REQUIRE(next_codepoint(&v, sv.end()) == 'Z');
        REQUIRE(v == sv.end());

        const std::string str("\xC3\xA9\x80");
        std::string::const_iterator i = str.begin();

        REQUIRE(next_codepoint(&i, str.end()) == 0xE9);
        REQUIRE(next_codepoint(&i, str.end()) == 0xFFFD);
        REQUIRE(i == str.end());
    }
    SECTION("signed char bytes")
    {
        const char buf[] = { '\xF0', '\x9F', '\x98', '\x80' };
        const signed char* s = reinterpret_cast<const signed char*>(buf);

        REQUIRE(next_codepoint(&s, s + 4) == 0x1F600);
    }
}
