#include <embr/math/scale.h>
#include <embr/math/vector.h>
#include <embr/dsp/v1/matrix.h>
#include <embr/dsp/v1/fp.h>

#include <estd/cstdint.h>

#include <catch2/catch_all.hpp>

#include "fixed-point-string.h"

#include <limits>
#include <type_traits>

using namespace embr;

namespace {

// Same layout as playground's cube coord
using fp = dsp::fixed_point<12, 4, dsp::FP_SIGNED>;

constexpr fp to_fp(double v) { return fp::from(v); }

}

TEST_CASE("math")
{
    SECTION("vector")
    {
        static_assert(!std::is_same_v<math::vector<float, 3>, dsp::matrix<float, 3>>);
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
    SECTION("multiply")
    {
        using vector = math::vector<int, 2>;
        vector a{ 1, 2 }, b{ 10, 20 };

        a *= 10;

        REQUIRE(a == b);
        REQUIRE(a != vector{ 10, 40 });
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

namespace {

struct other_tag {};

// Another tagged type of the same shape as math::vector<int, 3>
struct other_vec :
    dsp::detail::matrix<other_tag, int, 3>,
    dsp::mixins::matrix<other_vec, int>
{
    using base_type = dsp::detail::matrix<other_tag, int, 3>;
    using base_type::base_type;
};

template <class L, class R, class = void>
constexpr bool can_add = false;
template <class L, class R>
constexpr bool can_add<L, R, std::void_t<decltype(std::declval<L>() + std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_add_assign = false;
template <class L, class R>
constexpr bool can_add_assign<L, R, std::void_t<decltype(std::declval<L&>() += std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_equal = false;
template <class L, class R>
constexpr bool can_equal<L, R, std::void_t<decltype(std::declval<L>() == std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_not_equal = false;
template <class L, class R>
constexpr bool can_not_equal<L, R, std::void_t<decltype(std::declval<L>() != std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_epsilon_equal = false;
template <class L, class R>
constexpr bool can_epsilon_equal<L, R, std::void_t<decltype(
    dsp::detail::epsilon_equal(std::declval<L>(), std::declval<R>(), 0.1F))>> = true;

template <class L, class R, class = void>
constexpr bool can_dot = false;
template <class L, class R>
constexpr bool can_dot<L, R, std::void_t<decltype(math::dot(std::declval<L>(), std::declval<R>()))>> = true;

}

TEST_CASE("math: tags")
{
    using vec = math::vector<int, 3>;
    using mat = dsp::matrix<int, 3>;
    using vecf = math::vector<float, 3>;
    using matf = dsp::matrix<float, 3>;

    SECTION("tag of")
    {
        static_assert(std::is_void_v<dsp::internal::tag_of_t<mat>>);
        static_assert(std::is_void_v<dsp::internal::tag_of_t<int>>);
        static_assert(std::is_same_v<dsp::internal::tag_of_t<const vec&>, math::vector_tag>);
        static_assert(dsp::internal::is_compatible_tag_v<void, math::vector_tag>);
        static_assert(dsp::internal::is_compatible_tag_v<math::vector_tag, void>);
        static_assert(dsp::internal::is_compatible_tag_v<other_tag, other_tag>);
        static_assert(!dsp::internal::is_compatible_tag_v<other_tag, math::vector_tag>);
    }
    SECTION("tagged type wins")
    {
        constexpr vec v{ 1, 2, 3 };
        constexpr mat m{ 10, 20, 30 };

        constexpr auto vm = v + m;
        constexpr auto mv = m + v;

        static_assert(std::is_same_v<decltype(vm), const vec>);
        static_assert(std::is_same_v<decltype(mv), const vec>);
        static_assert(vm[0] == 11 && vm[1] == 22 && vm[2] == 33);
        static_assert(mv[0] == 11 && mv[1] == 22 && mv[2] == 33);
        static_assert(std::is_same_v<decltype(m - v), vec>);
        static_assert(std::is_same_v<decltype(m * v), vec>);
        static_assert(std::is_same_v<decltype(m / v), vec>);
        static_assert(std::is_same_v<decltype(m + m), mat>);
        static_assert(std::is_same_v<decltype(m * 2), mat>);

        REQUIRE((m - v)[2] == 27);
        REQUIRE((m * v)[1] == 40);
        REQUIRE((m / v)[2] == 10);

        // A same type lhs keeps its type, whatever the element type of the untagged rhs
        static_assert(std::is_same_v<decltype(vecf{} + mat{}), vecf>);
        static_assert(std::is_same_v<decltype(vecf{} + matf{}), vecf>);
        static_assert(std::is_same_v<decltype(matf{} + vecf{}), vecf>);
    }
    SECTION("compound assignment")
    {
        vec v{ 1, 2, 3 };
        const mat m{ 2, 3, 4 };

        REQUIRE(&(v *= m) == &v);
        REQUIRE(v == vec{ 2, 6, 12 });
        v += m;
        REQUIRE(v == vec{ 4, 9, 16 });
        v -= m;
        REQUIRE(v == vec{ 2, 6, 12 });
        v /= m;
        REQUIRE(v == vec{ 1, 2, 3 });

        mat n{ 1, 1, 1 };
        const vec w{ 5, 6, 7 };

        static_assert(std::is_same_v<decltype(n *= w), mat&>);
        n *= w;
        REQUIRE(n == mat{ 5, 6, 7 });
        n += w;
        REQUIRE(n == mat{ 10, 12, 14 });
    }
    SECTION("comparison")
    {
        constexpr vec v{ 1, 2, 3 };
        constexpr mat m{ 1, 2, 3 }, n{ 1, 2, 4 };

        static_assert(v == m && m == v);
        static_assert(v != n && n != v);
        static_assert(!(v != m) && !(m != v));

        const vecf vf{ 1, 2, 3 };
        const matf mf{ 1.05F, 2, 3 };

        REQUIRE(dsp::detail::epsilon_equal(vf, mf, 0.1F));
        REQUIRE(dsp::detail::epsilon_equal(mf, vf, 0.1F));
        REQUIRE(!dsp::detail::epsilon_equal(vf, mf, 0.01F));
    }
    SECTION("2d matrix * vector")
    {
        constexpr dsp::matrix<int, 2, 3> m{ { { 1, 2, 3 }, { 4, 5, 6 } } };
        constexpr math::vector<int, 3> v{ 1, 0, -1 };
        constexpr auto r = m * v;

        static_assert(std::is_same_v<decltype(r), const math::vector<int, 2>>);
        static_assert(r[0] == -2 && r[1] == -2);

        // Element type is that of T * U
        static_assert(std::is_same_v<
            decltype(dsp::matrix<int, 2, 3>{} * math::vector<float, 3>{}), math::vector<float, 2>>);
    }
    SECTION("distinct tags don't mix")
    {
        static_assert(can_add<vec, vec> && can_add<vec, mat> && can_add<mat, vec>);
        static_assert(can_add<other_vec, mat> && can_add<mat, other_vec>);
        static_assert(!can_add<vec, other_vec>);
        static_assert(!can_add<other_vec, vec>);

        static_assert(can_add_assign<vec, mat> && can_add_assign<mat, vec>);
        static_assert(!can_add_assign<vec, other_vec>);
        static_assert(!can_add_assign<other_vec, vec>);

        static_assert(can_equal<vec, mat> && can_equal<mat, vec>);
        static_assert(!can_equal<vec, other_vec>);
        static_assert(can_not_equal<vec, mat> && can_not_equal<mat, vec>);
        static_assert(!can_not_equal<other_vec, vec>);

        static_assert(can_epsilon_equal<vecf, matf> && can_epsilon_equal<matf, vecf>);
        static_assert(!can_epsilon_equal<vecf, math::vector<float, 4>>);
    }
    SECTION("dot is vector only")
    {
        static_assert(can_dot<vec, vec>);
        static_assert(!can_dot<mat, mat>);
        static_assert(!can_dot<vec, mat>);
        static_assert(!can_dot<mat, vec>);
    }
}

TEST_CASE("math: fixed_point")
{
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
    SECTION("fixed_point scalar")
    {
        // fixed_point is a scalar to ops, not an element wise rhs
        static_assert(dsp::detail::is_arithmetic_like_v<fp>);

        const vec2 v{ to_fp(1.5), to_fp(-2) };
        const vec2 r = v * to_fp(2);

        static_assert(std::is_same_v<decltype(v * to_fp(2)), vec2>);
        REQUIRE(r[0] == to_fp(3));
        REQUIRE(r[1] == to_fp(-4));

        vec2 m{ to_fp(1.5), to_fp(-2) };
        m *= to_fp(.5);

        REQUIRE(m[0] == to_fp(.75));
        REQUIRE(m[1] == to_fp(-1));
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

namespace {

// Whether rescale(v, from_max, to_max) is a constant expression
template <unsigned v, unsigned from_max, unsigned to_max, class = void>
struct constant_rescale : std::false_type {};

template <unsigned v, unsigned from_max, unsigned to_max>
struct constant_rescale<v, from_max, to_max,
    std::void_t<std::integral_constant<unsigned, math::rescale(v, from_max, to_max)>>> : std::true_type {};

}

TEST_CASE("math: scale")
{
    using math::clamp_unit;
    using math::quantize;
    using math::rescale;

    SECTION("rescale keeps both ends")
    {
        static_assert(rescale(0u, 31u, 255u) == 0);
        static_assert(rescale(31u, 31u, 255u) == 255);
        static_assert(rescale(255u, 255u, 15u) == 15);
        static_assert(rescale(uint8_t(15), uint8_t(15), uint8_t(255)) == 255);
        static_assert(std::is_same_v<decltype(rescale(uint8_t(1), uint8_t(1), uint8_t(1))), uint8_t>);
    }
    SECTION("rescale rounds to nearest, halves up")
    {
        // 16 / 31 * 255 = 131.6
        static_assert(rescale(16u, 31u, 255u) == 132);
        // 127 / 255 * 31 = 15.4, 128 / 255 * 31 = 15.56
        static_assert(rescale(127u, 255u, 31u) == 15);
        static_assert(rescale(128u, 255u, 31u) == 16);
        // Exactly half: 1 / 2 * 1 = 0.5 goes up, 1 / 4 * 2 = 0.5 too
        static_assert(rescale(1u, 2u, 1u) == 1);
        static_assert(rescale(1u, 4u, 2u) == 1);
    }
    SECTION("out of range input is not constant, it trips an assert")
    {
#ifndef NDEBUG
        static_assert(!constant_rescale<16, 15, 255>::value);
        static_assert(!constant_rescale<1, 0, 255>::value);
        // 0x10000 * 0x10000 doesn't fit 32 bits
        static_assert(!constant_rescale<0x10000, 0x10000, 0x10000>::value);
#endif
        static_assert(constant_rescale<15, 15, 255>::value);
    }
    SECTION("widening then narrowing is lossless")
    {
        for(unsigned from_max : { 1u, 3u, 15u, 31u, 63u })
            for(unsigned v = 0; v <= from_max; ++v)
                REQUIRE(rescale(rescale(v, from_max, 255u), 255u, from_max) == v);
    }
    SECTION("clamp_unit")
    {
        static_assert(clamp_unit(0.25f) == 0.25f);
        static_assert(clamp_unit(-0.5f) == 0.0f);
        static_assert(clamp_unit(1.5f) == 1.0f);
        static_assert(clamp_unit(0.5) == 0.5);
        REQUIRE(clamp_unit(std::numeric_limits<float>::quiet_NaN()) == 0.0f);
        REQUIRE(clamp_unit(std::numeric_limits<float>::infinity()) == 1.0f);
        REQUIRE(clamp_unit(-std::numeric_limits<float>::infinity()) == 0.0f);
        REQUIRE(clamp_unit(std::numeric_limits<double>::quiet_NaN()) == 0.0);
    }
    SECTION("quantize")
    {
        static_assert(quantize(0.0f, 255u) == 0);
        static_assert(quantize(1.0f, 255u) == 255);
        static_assert(quantize(0.5f, 255u) == 128);
        static_assert(quantize(0.5f, 31u) == 16);
        static_assert(quantize(2.0f, 15u) == 15);
        static_assert(quantize(-1.0f, 15u) == 0);
        static_assert(std::is_same_v<decltype(quantize(0.5f, uint8_t(255))), uint8_t>);
        REQUIRE(quantize(std::numeric_limits<float>::quiet_NaN(), 255u) == 0);

        for(unsigned v = 0; v <= 255; ++v)
            REQUIRE(quantize(float(v) / 255.0f, 255u) == v);
    }
}
