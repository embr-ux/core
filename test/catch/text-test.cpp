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
