#include <embr/math/vector.h>
#include <embr/dsp/v1/matrix.h>
#include <embr/dsp/v1/fp.h>

#include <estd/cstdint.h>

#include <catch2/catch_all.hpp>

#include "fixed-point-string.h"

#include <type_traits>

using namespace embr;

namespace {

// Same layout as playground's cube coord
using fp = dsp::fixed_point<12, 4, dsp::FP_SIGNED>;

constexpr fp to_fp(double v) { return fp::from(v); }

}

TEST_CASE("math")
{
    // vector is embr::dsp's type, so argument dependent lookup won't find these
    using math::operator+;
    using math::operator-;

    SECTION("vector")
    {
        static_assert(std::is_same_v<math::vector<float, 3>, dsp::matrix<float, 3>>);
        static_assert(sizeof(math::vector<int16_t, 4>) == sizeof(int16_t[4]));
    }
    SECTION("add")
    {
        SECTION("2")
        {
            constexpr math::vector<int, 2> a{ 1, 2 }, b{ 10, 20 };
            constexpr auto r = a + b;

            static_assert(std::is_same_v<decltype(r), const math::vector<int, 2>>);
            static_assert(r[0] == 11 && r[1] == 22);
        }
        SECTION("3")
        {
            const math::vector<float, 3> a{ 1.5F, -2, 4 }, b{ .5F, 2, -1 };
            const auto r = a + b;

            REQUIRE(r[0] == 2);
            REQUIRE(r[1] == 0);
            REQUIRE(r[2] == 3);
        }
        SECTION("4")
        {
            constexpr math::vector<int32_t, 4> a{ 1, 2, 3, 4 }, b{ -1, 5, 0, 100 };
            constexpr auto r = a + b;

            static_assert(r[0] == 0 && r[1] == 7 && r[2] == 3 && r[3] == 104);
        }
    }
    SECTION("subtract")
    {
        SECTION("2")
        {
            constexpr math::vector<int, 2> a{ 1, 2 }, b{ 10, 20 };
            constexpr auto r = a - b;

            static_assert(r[0] == -9 && r[1] == -18);
        }
        SECTION("3")
        {
            const math::vector<float, 3> a{ 1.5F, -2, 4 }, b{ .5F, 2, -1 };
            const auto r = a - b;

            REQUIRE(r[0] == 1);
            REQUIRE(r[1] == -4);
            REQUIRE(r[2] == 5);
        }
        SECTION("4")
        {
            constexpr math::vector<int32_t, 4> a{ 1, 2, 3, 4 }, b{ -1, 5, 0, 100 };
            constexpr auto r = a - b;

            static_assert(r[0] == 2 && r[1] == -3 && r[2] == 3 && r[3] == -96);
        }
    }
    SECTION("dot")
    {
        constexpr math::vector<int, 2> a2{ 3, 4 };
        constexpr math::vector<int, 4> a4{ 1, 2, 3, 4 }, b4{ 5, -6, 7, -8 };

        static_assert(math::dot(a2, a2) == 25);
        static_assert(math::dot(a4, b4) == 5 - 12 + 21 - 32);

        const math::vector<float, 3> a{ 1, 2, 3 }, b{ 4, -5, 6 };

        REQUIRE(math::dot(a, b) == 12);
        REQUIRE(math::dot(a, b) == math::dot(b, a));
    }
    SECTION("cross")
    {
        using vec3 = math::vector<int, 3>;

        constexpr vec3 x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 };
        constexpr vec3 a{ 2, -3, 5 }, b{ 7, 1, -4 };

        SECTION("right handed basis")
        {
            constexpr vec3 r = math::cross(x, y);

            static_assert(r[0] == z[0] && r[1] == z[1] && r[2] == z[2]);
            static_assert(math::cross(y, z)[0] == 1);
            static_assert(math::cross(z, x)[1] == 1);
        }
        SECTION("anticommutative")
        {
            const vec3 ab = math::cross(a, b), ba = math::cross(b, a);

            REQUIRE(ab[0] == -ba[0]);
            REQUIRE(ab[1] == -ba[1]);
            REQUIRE(ab[2] == -ba[2]);
        }
        SECTION("perpendicular")
        {
            constexpr vec3 r = math::cross(a, b);

            static_assert(math::dot(r, a) == 0);
            static_assert(math::dot(r, b) == 0);

            REQUIRE(r[0] == 7);
            REQUIRE(r[1] == 43);
            REQUIRE(r[2] == 23);
        }
        SECTION("parallel")
        {
            constexpr vec3 r = math::cross(a, a);

            static_assert(r[0] == 0 && r[1] == 0 && r[2] == 0);
        }
        SECTION("float")
        {
            const math::vector<float, 3> u{ 1, 2, 3 }, v{ -2, .5F, 4 };
            const auto r = math::cross(u, v);

            REQUIRE(r[0] == 6.5F);
            REQUIRE(r[1] == -10);
            REQUIRE(r[2] == 4.5F);
        }
    }
}

TEST_CASE("math: fixed_point")
{
    using math::operator+;
    using math::operator-;

    using fp4 = dsp::fixed_point<4, 4, dsp::FP_SIGNED>;
    using vec2 = math::vector<fp, 2>;
    using vec3 = math::vector<fp, 3>;

    SECTION("vector")
    {
        static_assert(sizeof(fp) == sizeof(int16_t));
        static_assert(sizeof(vec3) == sizeof(int16_t[3]));
        static_assert(to_fp(1.5).value() == 24);
    }
    SECTION("add")
    {
        constexpr vec3 a{ to_fp(1.5), to_fp(-2), to_fp(4.25) };
        constexpr vec3 b{ to_fp(.5), to_fp(2), to_fp(-1.0625) };
        constexpr vec3 r = a + b;

        static_assert(r[0] == to_fp(2));
        static_assert(r[1] == to_fp(0));
        static_assert(r[2] == to_fp(3.1875));
    }
    SECTION("subtract")
    {
        constexpr vec3 a{ to_fp(1.5), to_fp(-2), to_fp(4.25) };
        constexpr vec3 b{ to_fp(.5), to_fp(2), to_fp(-1.0625) };
        constexpr vec3 r = a - b;

        static_assert(r[0] == to_fp(1));
        static_assert(r[1] == to_fp(-4));
        static_assert(r[2] == to_fp(5.3125));
    }
    SECTION("dot")
    {
        constexpr vec3 a{ to_fp(1), to_fp(2), to_fp(3) }, b{ to_fp(4), to_fp(-5), to_fp(6) };
        constexpr vec2 c{ to_fp(.5), to_fp(.25) }, d{ to_fp(.5), to_fp(.75) };

        static_assert(math::dot(a, b) == to_fp(12));
        static_assert(math::dot(c, d) == to_fp(.4375));

        REQUIRE(math::dot(a, b) == math::dot(b, a));
    }
    SECTION("cross")
    {
        SECTION("integral")
        {
            constexpr vec3 a{ to_fp(2), to_fp(-3), to_fp(5) }, b{ to_fp(7), to_fp(1), to_fp(-4) };
            constexpr vec3 r = math::cross(a, b);

            static_assert(r[0] == to_fp(7) && r[1] == to_fp(43) && r[2] == to_fp(23));
            static_assert(math::dot(r, a) == to_fp(0));
            static_assert(math::dot(r, b) == to_fp(0));
        }
        SECTION("fractional")
        {
            constexpr vec3 u{ to_fp(1), to_fp(2), to_fp(3) }, v{ to_fp(-2), to_fp(.5), to_fp(4) };
            constexpr vec3 r = math::cross(u, v);

            static_assert(r[0] == to_fp(6.5));
            static_assert(r[1] == to_fp(-10));
            static_assert(r[2] == to_fp(4.5));
        }
    }
    SECTION("promotion")
    {
        // No widening: the product keeps the mantissa and takes the wider exponent
        static_assert(std::is_same_v<decltype(fp{} * fp{}), fp>);
        static_assert(std::is_same_v<decltype(fp4{} * fp{}), fp>);
        static_assert(std::is_same_v<
            decltype(dsp::matrix<fp4, 3, 3>{} * vec3{}), vec3>);
        static_assert(std::is_same_v<
            decltype(dsp::matrix<fp, 2, 2>{} * dsp::matrix<fp, 2, 2>{}), dsp::matrix<fp, 2, 2>>);
    }
    SECTION("precision")
    {
        SECTION("intermediate")
        {
            // 640 * 640 raw overflows int16_t, but the multiply runs as int
            // before the shift back down
            static_assert(to_fp(40) * to_fp(40) == to_fp(1600));
        }
        SECTION("truncation")
        {
            // 1/32 isn't representable.  The shift floors, so it goes toward
            // negative infinity rather than zero
            static_assert((to_fp(.25) * to_fp(.125)).value() == 0);
            static_assert((to_fp(-.25) * to_fp(.125)).value() == -1);
        }
        SECTION("dot truncates per term")
        {
            // Each 1/32 product floors to 0 before the sum, though the exact
            // 1/16 is representable
            constexpr vec2 a{ to_fp(.25), to_fp(.25) }, b{ to_fp(.125), to_fp(.125) };

            static_assert(math::dot(a, b) == to_fp(0));
        }
    }
    SECTION("matrix * vector")
    {
        // Not constexpr, since fixed_point's += isn't
        const dsp::matrix<fp, 3, 3> m{{
            { to_fp(1), to_fp(2), to_fp(0) },
            { to_fp(0), to_fp(.5), to_fp(-1) },
            { to_fp(.25), to_fp(0), to_fp(1) } }};
        const vec3 v{ to_fp(2), to_fp(4), to_fp(-8) };
        const vec3 r = m * v;

        REQUIRE(r[0] == to_fp(10));
        REQUIRE(r[1] == to_fp(10));
        REQUIRE(r[2] == to_fp(-7.5));

        SECTION("mixed exponent")
        {
            const dsp::matrix<fp4, 3, 3> m4{{
                { fp4::from(1), fp4::from(0), fp4::from(0) },
                { fp4::from(0), fp4::from(-.5), fp4::from(0) },
                { fp4::from(0), fp4::from(0), fp4::from(2) } }};
            const vec3 r4 = m4 * vec3{ to_fp(100), to_fp(100), to_fp(100) };

            REQUIRE(r4[0] == to_fp(100));
            REQUIRE(r4[1] == to_fp(-50));
            REQUIRE(r4[2] == to_fp(200));
        }
    }
    SECTION("matrix * matrix")
    {
        const dsp::matrix<fp, 2, 2> a{{ { to_fp(1), to_fp(.5) }, { to_fp(-2), to_fp(3) } }};
        const dsp::matrix<fp, 2, 2> b{{ { to_fp(2), to_fp(0) }, { to_fp(4), to_fp(-.25) } }};
        const dsp::matrix<fp, 2, 2> r = a * b;

        REQUIRE(r[0][0] == to_fp(4));
        REQUIRE(r[0][1] == to_fp(-.125));
        REQUIRE(r[1][0] == to_fp(8));
        REQUIRE(r[1][1] == to_fp(-.75));
    }
}
