#include <embr/dsp/v1/matrix.h>
#include <embr/dsp/v1/vector.h>

#include <catch2/catch_all.hpp>

#include <cstdint>
#include <type_traits>

using namespace embr;

TEST_CASE("dsp")
{
    SECTION("layout")
    {
        static_assert(sizeof(dsp::vector<uint8_t, 2>) == 2);
        static_assert(sizeof(dsp::vector<uint8_t, 3>) == 3);
        static_assert(sizeof(dsp::vector<uint8_t, 4>) == 4);
        static_assert(sizeof(dsp::matrix<uint8_t, 2, 2>) == 4);
        static_assert(sizeof(dsp::matrix<uint8_t, 3, 3>) == 9);
        static_assert(sizeof(dsp::matrix<uint8_t, 4, 4>) == 16);
        static_assert(sizeof(dsp::matrix<uint8_t, 3, 4>) == 12);

        static_assert(std::is_trivially_copyable_v<dsp::vector<uint8_t, 3>>);
        static_assert(std::is_trivially_copyable_v<dsp::matrix<uint8_t, 4, 4>>);
        static_assert(std::is_aggregate_v<dsp::vector<uint8_t, 3>>);
        static_assert(std::is_aggregate_v<dsp::matrix<uint8_t, 4, 4>>);
    }
    SECTION("vector")
    {
        dsp::vector<uint8_t, 3> v{ 1, 2, 3 };
        const auto& cv = v;

        static_assert(dsp::vector<uint8_t, 3>::size() == 3);

        REQUIRE(v[0] == 1);
        REQUIRE(cv[2] == 3);

        v[1] = 200;

        REQUIRE(cv[1] == 200);
    }
    SECTION("matrix")
    {
        dsp::matrix<uint8_t, 2, 3> m{{ { 1, 2, 3 }, { 4, 5, 6 } }};
        const auto& cm = m;

        static_assert(decltype(m)::rows() == 2);
        static_assert(decltype(m)::cols() == 3);

        REQUIRE(m[0][2] == 3);
        REQUIRE(cm[1][0] == 4);

        m[1][2] = 255;

        REQUIRE(cm[1][2] == 255);
    }
    SECTION("multiply")
    {
        SECTION("matrix * matrix")
        {
            constexpr dsp::matrix<uint8_t, 2, 3> lhs{{ { 1, 2, 3 }, { 4, 5, 6 } }};
            constexpr dsp::matrix<uint8_t, 3, 2> rhs{{ { 7, 8 }, { 9, 10 }, { 11, 12 } }};

            constexpr auto r = lhs * rhs;

            static_assert(std::is_same_v<decltype(r), const dsp::matrix<int, 2, 2>>);
            static_assert(r[0][0] == 58);

            REQUIRE(r[0][1] == 64);
            REQUIRE(r[1][0] == 139);
            REQUIRE(r[1][1] == 154);
        }
        SECTION("matrix * vector")
        {
            dsp::matrix<uint8_t, 3, 3> m{{ { 1, 0, 0 }, { 0, 2, 0 }, { 0, 0, 3 } }};
            dsp::vector<uint8_t, 3> v{ 255, 255, 255 };

            auto r = m * v;

            static_assert(std::is_same_v<decltype(r), dsp::vector<int, 3>>);

            // No uint8_t wraparound, caller decides how to narrow
            REQUIRE(r[0] == 255);
            REQUIRE(r[1] == 510);
            REQUIRE(r[2] == 765);
        }
    }
}
