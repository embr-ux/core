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
