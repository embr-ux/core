#include <embr/math/affine.h>

#include <catch2/catch_all.hpp>

#include <cmath>

using namespace embr;

namespace {

using vec2 = math::vector<int, 2>;
using vec3 = math::vector<float, 3>;
using a2 = math::affine2<int>;
using a3 = math::affine3<float>;

constexpr float pi = 3.14159265358979323846f;

// Element wise near, for rotation results
bool near(const vec3& a, const vec3& b, float eps = 1e-5f)
{
    for(std::size_t i = 0; i < 3; ++i)
        if(std::fabs(a[i] - b[i]) > eps) return false;

    return true;
}

// linear * p the long way, element type int
constexpr vec2 apply(const a2& m, const vec2& p)
{
    return { m.linear[0][0] * p[0] + m.linear[0][1] * p[1] + m.offset[0],
             m.linear[1][0] * p[0] + m.linear[1][1] * p[1] + m.offset[1] };
}

}

TEST_CASE("math: affine")
{
    SECTION("affine2 point transform")
    {
        constexpr a2 m{ {{ { 2, 3 }, { 4, 5 } }}, { 6, 7 } };
        constexpr vec2 p{ 1, 2 };
        constexpr vec2 r = m * p;

        static_assert(r[0] == 2 * 1 + 3 * 2 + 6);
        static_assert(r[1] == 4 * 1 + 5 * 2 + 7);

        const vec2 q = m * p;

        REQUIRE(q[0] == 14);
        REQUIRE(q[1] == 21);
    }
    SECTION("affine3 point transform")
    {
        constexpr a3 m{ {{ { 1, 2, 3 }, { 0, 1, 4 }, { 5, 6, 0 } }}, { 10, 20, 30 } };
        constexpr vec3 p{ 1, 2, 3 };
        constexpr vec3 r = m * p;

        static_assert(r[0] == 1 + 4 + 9 + 10);
        static_assert(r[1] == 0 + 2 + 12 + 20);
        static_assert(r[2] == 5 + 12 + 0 + 30);

        const vec3 q = m * p;

        REQUIRE(q[0] == 24);
        REQUIRE(q[1] == 34);
        REQUIRE(q[2] == 47);
    }
    SECTION("composition order")
    {
        constexpr a2 a{ {{ { 1, 2 }, { 3, 4 } }}, { 5, 6 } };
        constexpr a2 b{ {{ { 0, 1 }, { 1, 0 } }}, { 7, 8 } };
        constexpr vec2 p{ 2, 3 };

        constexpr vec2 lhs = (a * b) * p;
        constexpr vec2 rhs = a * (b * p);

        static_assert(lhs[0] == rhs[0] && lhs[1] == rhs[1]);
        static_assert(apply(a * b, p)[0] == lhs[0] && apply(a * b, p)[1] == lhs[1]);

        // b swaps and shifts to (10, 10), then a
        static_assert(lhs[0] == 1 * 10 + 2 * 10 + 5);
        static_assert(lhs[1] == 3 * 10 + 4 * 10 + 6);

        const a3 ra = math::rotation_x(0.7f);
        const a3 rb = math::rotation_y(-0.3f);
        constexpr vec3 v{ 0.5f, -1.5f, 2.0f };

        REQUIRE(near((ra * rb) * v, ra * (rb * v)));
    }
    SECTION("translation")
    {
        constexpr a2 t = math::translation(vec2{ 4, -5 });
        constexpr vec2 p{ 1, 2 };
        constexpr vec2 r = t * p;

        static_assert(r[0] == 5 && r[1] == -3);
        static_assert(t.linear[0][0] == 1 && t.linear[1][1] == 1);
        static_assert(t.linear[0][1] == 0 && t.linear[1][0] == 0);
    }
    SECTION("scaling")
    {
        constexpr a3 s = math::scaling(vec3{ 2, 3, 4 });
        constexpr vec3 p{ 1, 1, 1 };
        constexpr vec3 r = s * p;

        static_assert(r[0] == 2 && r[1] == 3 && r[2] == 4);
        static_assert(s.linear[0][1] == 0 && s.linear[2][0] == 0);
        static_assert(s.offset[0] == 0 && s.offset[1] == 0 && s.offset[2] == 0);

        constexpr a2 s2 = math::scaling(vec2{ -1, 5 });
        constexpr vec2 r2 = s2 * vec2{ 3, 2 };

        static_assert(r2[0] == -3 && r2[1] == 10);
    }
    SECTION("scaled")
    {
        constexpr a3 m{ {{ { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } }}, { 10, 11, 12 } };
        constexpr a3 g = math::scaled(m, vec3{ 2, -3, 1 });

        static_assert(g.linear[0][0] == 2 && g.linear[0][1] == 4 && g.linear[0][2] == 6);
        static_assert(g.linear[1][0] == -12 && g.linear[1][1] == -15 && g.linear[1][2] == -18);
        static_assert(g.linear[2][0] == 7 && g.linear[2][1] == 8 && g.linear[2][2] == 9);
        static_assert(g.offset[0] == 20 && g.offset[1] == -33 && g.offset[2] == 12);

        // scaled(m, { x, y, 1 }) generalizes the cube's scaled_xy
        constexpr a3 xy = math::scaled(m, vec3{ 2.5f, 0.5f, 1 });
        constexpr vec3 p{ 1, 2, 3 };
        constexpr vec3 mp = m * p;
        constexpr vec3 r = xy * p;

        static_assert(r[0] == mp[0] * 2.5f);
        static_assert(r[1] == mp[1] * 0.5f);
        static_assert(r[2] == mp[2]);

        // Same as composing with the scaling on the left
        const a3 c = math::scaling(vec3{ 2, -3, 1 }) * m;

        for(std::size_t i = 0; i < 3; ++i)
        {
            for(std::size_t j = 0; j < 3; ++j)
                REQUIRE(c.linear[i][j] == g.linear[i][j]);

            REQUIRE(c.offset[i] == g.offset[i]);
        }
    }
    SECTION("rotation<2>")
    {
        const math::affine2<float> r = math::rotation<2>(pi / 2);
        const math::vector<float, 2> e = r * math::vector<float, 2>{ 1, 0 };

        REQUIRE(std::fabs(e[0]) < 1e-6f);
        REQUIRE(std::fabs(e[1] - 1) < 1e-6f);

        const math::affine2<float> q = math::rotation<2>(pi / 6);
        const math::vector<float, 2> f = q * math::vector<float, 2>{ 0, 1 };

        REQUIRE(f[0] == Catch::Approx(-0.5f));
        REQUIRE(f[1] == Catch::Approx(std::sqrt(3.0f) / 2));
    }
    SECTION("rotation_x, rotation_y, rotation_z")
    {
        const vec3 x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 };

        // 90 degrees, right handed: each axis turns toward the next
        REQUIRE(near(math::rotation_z(pi / 2) * x, y));
        REQUIRE(near(math::rotation_x(pi / 2) * y, z));
        REQUIRE(near(math::rotation_y(pi / 2) * z, x));

        REQUIRE(near(math::rotation_z(pi / 2) * y, vec3{ -1, 0, 0 }));
        REQUIRE(near(math::rotation_x(pi / 2) * z, vec3{ 0, -1, 0 }));
        REQUIRE(near(math::rotation_y(pi / 2) * x, vec3{ 0, 0, -1 }));

        // Arbitrary angle: the axis itself stays put, the plane turns by cos and sin
        const float a = 0.4f;
        const float c = std::cos(a), s = std::sin(a);

        REQUIRE(near(math::rotation_x(a) * x, x));
        REQUIRE(near(math::rotation_y(a) * y, y));
        REQUIRE(near(math::rotation_z(a) * z, z));

        REQUIRE(near(math::rotation_x(a) * y, vec3{ 0, c, s }));
        REQUIRE(near(math::rotation_y(a) * z, vec3{ s, 0, c }));
        REQUIRE(near(math::rotation_z(a) * x, vec3{ c, s, 0 }));

        // rotation_z is the 2D rotation on x and y
        REQUIRE(near(math::rotation<3>(a) * vec3{ 0.3f, -0.8f, 0.2f },
            math::rotation_z(a) * vec3{ 0.3f, -0.8f, 0.2f }));
    }
    SECTION("inverse_rotate")
    {
        const vec3 x{ 1, 0, 0 }, y{ 0, 1, 0 }, z{ 0, 0, 1 };
        const float a = -1.1f;

        for(const a3& r : { math::rotation_x(a), math::rotation_y(a), math::rotation_z(a) })
        {
            REQUIRE(near(math::inverse_rotate(r.linear, r * x), x));
            REQUIRE(near(math::inverse_rotate(r.linear, r * y), y));
            REQUIRE(near(math::inverse_rotate(r.linear, r * z), z));
        }

        // Undoes a 90 degree turn about z: y goes back to x
        REQUIRE(near(math::inverse_rotate(math::rotation_z(pi / 2).linear, y), x));
    }
}
