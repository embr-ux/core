#include <embr/math/vector.h>

#include <estd/cstdint.h>

#include <catch2/catch_all.hpp>

#include <type_traits>

using namespace embr;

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
