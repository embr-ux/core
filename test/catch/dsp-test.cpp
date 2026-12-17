#include <embr/dsp/v1/matrix.h>
#include <embr/dsp/v1/matrix/traits.h>

#include <estd/cstdint.h>

#include <catch2/catch_all.hpp>

#include <type_traits>

using namespace embr;

// Exercises every 2D scalar op and verifies every element of every row, guarding
// the flat walk against being miscompiled.  Scalar comes in through a volatile
// so the compiler can't constant fold the results
template <class T, std::size_t R, std::size_t C>
static void scalar_flat_walk(T scalar)
{
    using matrix_type = dsp::matrix<T, R, C>;

    volatile T vs = scalar;
    const T s = vs;

    matrix_type initial;

    for(std::size_t r = 0; r < R; ++r)
        for(std::size_t c = 0; c < C; ++c)
            initial[r][c] = T(r * C + c + 1);

    for(int op = 0; op < 4; ++op)
    {
        matrix_type m = initial;

        switch(op)
        {
            case 0: m += s; break;
            case 1: m -= s; break;
            case 2: m *= s; break;
            case 3: m /= s; break;
        }

        for(std::size_t r = 0; r < R; ++r)
            for(std::size_t c = 0; c < C; ++c)
            {
                T expected = initial[r][c];

                switch(op)
                {
                    case 0: expected += s; break;
                    case 1: expected -= s; break;
                    case 2: expected *= s; break;
                    case 3: expected /= s; break;
                }

                INFO("op " << op << " row " << r << " col " << c);
                REQUIRE(m[r][c] == expected);
            }
    }
}

TEST_CASE("dsp")
{
    SECTION("layout")
    {
        static_assert(sizeof(dsp::matrix<uint8_t, 2>) == 2);
        static_assert(sizeof(dsp::matrix<uint8_t, 3>) == 3);
        static_assert(sizeof(dsp::matrix<uint8_t, 4>) == 4);
        static_assert(sizeof(dsp::matrix<uint8_t, 2, 2>) == 4);
        static_assert(sizeof(dsp::matrix<uint8_t, 3, 3>) == 9);
        static_assert(sizeof(dsp::matrix<uint8_t, 4, 4>) == 16);
        static_assert(sizeof(dsp::matrix<uint8_t, 3, 4>) == 12);

        // Exactly the plain array, no base or padding overhead
        static_assert(sizeof(dsp::matrix<uint16_t, 3>) == sizeof(uint16_t[3]));
        static_assert(sizeof(dsp::matrix<int, 4>) == sizeof(int[4]));
        static_assert(sizeof(dsp::matrix<float, 3, 3>) == sizeof(float[3][3]));
        static_assert(sizeof(dsp::matrix<int16_t, 2, 4>) == sizeof(int16_t[2][4]));

        static_assert(std::is_trivially_copyable_v<dsp::matrix<uint8_t, 3>>);
        static_assert(std::is_trivially_copyable_v<dsp::matrix<uint8_t, 4, 4>>);
        //static_assert(std::is_aggregate_v<dsp::matrix<uint8_t, 3>>);
        static_assert(std::is_aggregate_v<dsp::matrix<uint8_t, 4, 4>>);
    }
    SECTION("ctad")
    {
        using matrix = dsp::matrix<uint8_t, 3>;
        static_assert(dsp::mat1d(0, 0) == dsp::matrix<int, 2>{0, 0});

        matrix v{0, 1, 2};
        auto v3 = dsp::mat1d(uint8_t(0), 0, 1);

        v3 = v + v3;
        v += dsp::mat1d(0, 0, 1);

        REQUIRE(v == v3);
    }
    SECTION("1d")
    {
        using matrix = dsp::matrix<uint8_t, 3>;
        matrix v{ 1, 2, 3 }, v2{ 4, 5, 6 };
        const auto& cv = v;

        static_assert(matrix::size() == 3);

        REQUIRE(v[0] == 1);
        REQUIRE(cv[2] == 3);

        v[1] = 200;

        REQUIRE(cv[1] == 200);

        v += v2;

        REQUIRE(v == matrix{ 5, 205, 9 });
        REQUIRE(v - v2 == matrix{ 1, 200, 3 });
    }
    SECTION("2d")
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
        SECTION("2d * 2d")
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
        SECTION("2d * 1d")
        {
            constexpr dsp::matrix<uint8_t, 3, 3> m{{ { 1, 0, 0 }, { 0, 2, 0 }, { 0, 0, 3 } }};
            constexpr dsp::matrix<uint8_t, 3> v{ 255, 255, 255 };

            constexpr auto r = m * v;

            static_assert(std::is_same_v<decltype(r), const dsp::matrix<int, 3>>);
            static_assert(r.size() == 3);

            // No uint8_t wraparound, caller decides how to narrow
            REQUIRE(r[0] == 255);
            REQUIRE(r[1] == 510);
            REQUIRE(r[2] == 765);
        }
    }
    SECTION("scalar")
    {
        SECTION("1d")
        {
            dsp::matrix<int, 3> v{ 2, 4, 6 };

            REQUIRE(&(v += 1) == &v);
            REQUIRE(v[0] == 3);
            REQUIRE(v[2] == 7);

            v -= 3;
            REQUIRE(v[0] == 0);
            REQUIRE(v[1] == 2);

            v *= 5;
            REQUIRE(v[1] == 10);
            REQUIRE(v[2] == 20);

            v /= 2;
            REQUIRE(v[0] == 0);
            REQUIRE(v[1] == 5);
            REQUIRE(v[2] == 10);
        }
        SECTION("2d")
        {
            dsp::matrix<int, 2, 3> m{{ { 1, 2, 3 }, { 4, 5, 6 } }};

            REQUIRE(&(m *= 2) == &m);
            REQUIRE(m[0][0] == 2);
            REQUIRE(m[1][2] == 12);

            m += 1;
            REQUIRE(m[0][1] == 5);
            REQUIRE(m[1][0] == 9);

            m -= 1;
            m /= 2;
            REQUIRE(m[0][0] == 1);
            REQUIRE(m[1][2] == 6);

            dsp::matrix<int, 2, 2> m2{{ { 8, 4 }, { 2, 6 } }};
            m2 /= 2;
            m2 -= 1;

            REQUIRE(m2[0][0] == 3);
            REQUIRE(m2[0][1] == 1);
            REQUIRE(m2[1][0] == 0);
            REQUIRE(m2[1][1] == 2);
        }
        SECTION("constexpr")
        {
            constexpr auto v = []
            {
                dsp::matrix<int, 2> v{ 1, 2 };
                v *= 3;
                v += 1;
                return v;
            }();

            static_assert(v[0] == 4);
            static_assert(v[1] == 7);

            // 2D scalar ops are not constexpr, see flat walk comment
        }
        SECTION("uint8_t wrap")
        {
            // Documents current behavior, see DEBT on wrap vs clamp
            dsp::matrix<uint8_t, 2> v{ 200, 100 };
            v *= 2;

            REQUIRE(v[0] == 144);
            REQUIRE(v[1] == 200);

            dsp::matrix<uint8_t, 2, 2> m{{ { 0, 10 }, { 250, 255 } }};
            m -= 1;

            REQUIRE(m[0][0] == 255);
            REQUIRE(m[0][1] == 9);

            m += 10;

            REQUIRE(m[1][0] == 3);
            REQUIRE(m[1][1] == 8);
        }
        SECTION("2d flat walk")
        {
            scalar_flat_walk<float, 2, 3>(1.5f);
            scalar_flat_walk<float, 3, 3>(-2.0f);
            scalar_flat_walk<float, 4, 4>(0.25f);
            scalar_flat_walk<float, 3, 5>(3.0f);

            scalar_flat_walk<int32_t, 2, 3>(3);
            scalar_flat_walk<int32_t, 3, 3>(-7);
            scalar_flat_walk<int32_t, 4, 4>(5);
            scalar_flat_walk<int32_t, 3, 5>(2);

            // Includes wrap, see DEBT on wrap vs clamp
            scalar_flat_walk<uint8_t, 2, 3>(3);
            scalar_flat_walk<uint8_t, 3, 3>(7);
            scalar_flat_walk<uint8_t, 4, 4>(20);
            scalar_flat_walk<uint8_t, 3, 5>(2);
        }
        SECTION("aliased scalar")
        {
            // Scalar is taken by value, so using an element of the matrix itself
            // applies the original value to every element
            dsp::matrix<int, 3> v{ 3, 4, 5 };
            v *= v[0];

            REQUIRE(v[0] == 9);
            REQUIRE(v[1] == 12);
            REQUIRE(v[2] == 15);

            v += v[0];

            REQUIRE(v[0] == 18);
            REQUIRE(v[1] == 21);
            REQUIRE(v[2] == 24);

            dsp::matrix<int, 2, 2> m{{ { 2, 3 }, { 4, 5 } }};
            m *= m[0][0];

            REQUIRE(m[0][0] == 4);
            REQUIRE(m[0][1] == 6);
            REQUIRE(m[1][0] == 8);
            REQUIRE(m[1][1] == 10);

            m += m[0][0];

            REQUIRE(m[0][0] == 8);
            REQUIRE(m[0][1] == 10);
            REQUIRE(m[1][0] == 12);
            REQUIRE(m[1][1] == 14);
        }
    }
}

// What detail::ops asks of its operands: operator[] and a constexpr size()
namespace {

struct point2
{
    int x, y;

    static constexpr std::size_t size() { return 2; }
    constexpr int& operator[](std::size_t i) { return i == 0 ? x : y; }
    constexpr const int& operator[](std::size_t i) const { return i == 0 ? x : y; }
};

struct unsized { int x; int operator[](std::size_t) const { return x; } };
struct unindexed { static constexpr std::size_t size() { return 1; } };

using point_ops = dsp::detail::ops;

constexpr auto add = [](int lhs, int rhs) { return lhs + rhs; };
constexpr auto times = [](int lhs, int rhs) { return lhs * rhs; };
constexpr auto add_assign = [](int& lhs, int rhs) { lhs += rhs; };
constexpr auto times_assign = [](int& lhs, int rhs) { lhs *= rhs; };

}

namespace {

struct pair_tag {};

// Leaf type over a tagged matrix, listing the mixins itself
template <class T>
struct tagged_pair :
    dsp::detail::matrix<pair_tag, T, 2>,
    dsp::mixins::matrix<tagged_pair<T>, T>
{
    using base_type = dsp::detail::matrix<pair_tag, T, 2>;
    using base_type::base_type;
};

}

TEST_CASE("dsp ops")
{
    SECTION("scalar operators on a matrix")
    {
        using matrix = dsp::matrix<int, 3>;

        // Each element, not just the last one or the whole matrix
        REQUIRE(matrix{ 1, 2, 3 } * 2 == matrix{ 2, 4, 6 });
        REQUIRE(matrix{ 1, 2, 3 } + 10 == matrix{ 11, 12, 13 });
        REQUIRE(matrix{ 5, 6, 7 } - 1 == matrix{ 4, 5, 6 });

        matrix m{ 1, 2, 3 };

        REQUIRE(&(m *= 2) == &m);
        REQUIRE(m == matrix{ 2, 4, 6 });
    }
    SECTION("matrix with matrix")
    {
        using matrix = dsp::matrix<int, 3>;

        REQUIRE(matrix{ 1, 2, 3 } + matrix{ 10, 20, 30 } == matrix{ 11, 22, 33 });

        matrix m{ 1, 2, 3 };
        m -= matrix{ 1, 1, 1 };
        REQUIRE(m == matrix{ 0, 1, 2 });
    }
    SECTION("narrow matrix with int scalar")
    {
        // An int literal is converted to T, not mistaken for an element wise rhs
        using matrix16 = dsp::matrix<int16_t, 2>;

        REQUIRE(matrix16{ 100, -200 } * 2 == matrix16{ 200, -400 });
        REQUIRE(matrix16{ 100, -200 } + 1 == matrix16{ 101, -199 });

        // Mixin converts each result back to T, after applying the scalar as is
        REQUIRE(matrix16{ 100, -200 } * 2.5 == matrix16{ 250, -500 });

        matrix16 h{ 100, -200 };
        h *= 2.5;
        REQUIRE(h == matrix16{ 250, -500 });

        matrix16 m{ 100, -200 };
        REQUIRE(&(m *= 3) == &m);
        REQUIRE(m == matrix16{ 300, -600 });
        m -= 1;
        REQUIRE(m == matrix16{ 299, -601 });

        // Scalar is converted to uint8_t before use, see DEBT on wrap vs clamp
        using matrix8 = dsp::matrix<uint8_t, 2>;

        REQUIRE(matrix8{ 200, 100 } * 2 == matrix8{ 144, 200 });
        matrix8 v{ 10, 20 };
        v *= 2;
        REQUIRE(v == matrix8{ 20, 40 });
        v += 257;
        REQUIRE(v == matrix8{ 21, 41 });
    }
    SECTION("leaf type over a tagged matrix returns itself")
    {
        using tagged = tagged_pair<int>;

        constexpr tagged lhs{ 1, 2 };

        static_assert(std::is_same_v<decltype(lhs + lhs), tagged>);
        static_assert(std::is_same_v<decltype(lhs * 3), tagged>);
        static_assert(lhs + tagged{ 10, 20 } == tagged{ 11, 22 });
        static_assert(lhs * 3 == tagged{ 3, 6 });

        tagged m{ 1, 2 };

        static_assert(std::is_same_v<decltype(m += lhs), tagged&>);
        static_assert(std::is_same_v<decltype(m *= 2), tagged&>);
        REQUIRE(&(m += lhs) == &m);
        REQUIRE(&(m *= 2) == &m);
        REQUIRE(m == tagged{ 4, 8 });
    }
    SECTION("concept")
    {
        static_assert(dsp::detail::is_fixed_indexable_v<point2>);
        static_assert(dsp::detail::is_fixed_indexable_v<const point2&>);
        static_assert(dsp::detail::is_fixed_indexable_v<dsp::matrix<int, 3>>);
        static_assert(!dsp::detail::is_fixed_indexable_v<int>);
        static_assert(!dsp::detail::is_fixed_indexable_v<unsized>);
        static_assert(!dsp::detail::is_fixed_indexable_v<unindexed>);

#if __cpp_concepts
        static_assert(dsp::concepts::FixedIndexable<point2>);
        static_assert(dsp::concepts::FixedIndexable<dsp::matrix<int, 3>>);
        static_assert(!dsp::concepts::FixedIndexable<int>);
        static_assert(!dsp::concepts::FixedIndexable<unsized>);
        static_assert(!dsp::concepts::FixedIndexable<unindexed>);
#endif
    }
    SECTION("non matrix type")
    {
        constexpr point2 lhs{ 1, 2 };

        // Returns the lhs's own type, scalar and element wise
        constexpr point2 scaled = point_ops::rvalue(lhs, 3, times);
        static_assert(scaled.x == 3 && scaled.y == 6);

        constexpr point2 sum = point_ops::rvalue(lhs, point2{ 10, 20 }, add);
        static_assert(sum.x == 11 && sum.y == 22);

        static_assert(std::is_same_v<std::decay_t<decltype(sum)>, point2>);

        constexpr point2 assigned = []
        {
            point2 p{ 1, 2 };
            point_ops::assign(p, 4, times_assign);
            point_ops::assign(p, point2{ 1, 1 }, add_assign);
            return p;
        }();
        static_assert(assigned.x == 5 && assigned.y == 9);

        // No conversion to T inside ops: the scalar reaches op as is (the
        // mixins add that), so a narrowing op result here is the caller's to cast
        constexpr point2 scaled_half = point_ops::rvalue(point2{ 2, 3 }, 1.5,
            [](int v, double s) { return int(v * s); });
        static_assert(scaled_half.x == 3 && scaled_half.y == 4);

        // Non int arithmetic scalars convert to int via op's parameters
        constexpr point2 scaled8 = point_ops::rvalue(lhs, uint8_t(3), times);
        static_assert(scaled8.x == 3 && scaled8.y == 6);

        constexpr point2 assigned16 = []
        {
            point2 p{ 1, 2 };
            point_ops::assign(p, int16_t(5), add_assign);
            return p;
        }();
        static_assert(assigned16.x == 6 && assigned16.y == 7);

        int total = 0;
        point_ops::visit(lhs, [&](int v) { total += v; }, std::make_index_sequence<2>{});
        REQUIRE(total == 3);

        // First element only
        int first = 0;
        point_ops::visit(lhs, [&](int v) { first += v; }, std::make_index_sequence<1>{});
        REQUIRE(first == 1);
    }
}

namespace {

struct tag_a {};
struct tag_b {};

template <class Tag>
struct tagged3 :
    dsp::detail::matrix<Tag, int, 3>,
    dsp::mixins::matrix<tagged3<Tag>, int>
{
    using base_type = dsp::detail::matrix<Tag, int, 3>;
    using base_type::base_type;
};

using mat_a = tagged3<tag_a>;
using mat_b = tagged3<tag_b>;

template <class L, class R, class = void>
constexpr bool can_add = false;
template <class L, class R>
constexpr bool can_add<L, R, std::void_t<decltype(std::declval<L>() + std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_assign = false;
template <class L, class R>
constexpr bool can_assign<L, R, std::void_t<decltype(std::declval<L&>() *= std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_eq = false;
template <class L, class R>
constexpr bool can_eq<L, R, std::void_t<decltype(std::declval<L>() == std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_ne = false;
template <class L, class R>
constexpr bool can_ne<L, R, std::void_t<decltype(std::declval<L>() != std::declval<R>())>> = true;

template <class L, class R, class = void>
constexpr bool can_epsilon_equal = false;
template <class L, class R>
constexpr bool can_epsilon_equal<L, R, std::void_t<decltype(
    dsp::detail::epsilon_equal(std::declval<L>(), std::declval<R>(), 0.1F))>> = true;

}

TEST_CASE("dsp tags")
{
    using mat = dsp::matrix<int, 3>;

    SECTION("tag of")
    {
        static_assert(std::is_void_v<dsp::internal::tag_of_t<mat>>);
        static_assert(std::is_void_v<dsp::internal::tag_of_t<int>>);
        static_assert(std::is_same_v<dsp::internal::tag_of_t<const mat_a&>, tag_a>);
        static_assert(dsp::internal::is_compatible_tag_v<void, tag_a>);
        static_assert(dsp::internal::is_compatible_tag_v<tag_a, void>);
        static_assert(dsp::internal::is_compatible_tag_v<tag_a, tag_a>);
        static_assert(!dsp::internal::is_compatible_tag_v<tag_a, tag_b>);
    }
    SECTION("tagged type wins")
    {
        constexpr mat_a a{ 1, 2, 3 };
        constexpr mat m{ 10, 20, 30 };
        constexpr mat_a am = a + m;
        constexpr mat_a ma = m + a;

        static_assert(std::is_same_v<decltype(a + m), mat_a>);
        static_assert(std::is_same_v<decltype(m + a), mat_a>);
        static_assert(std::is_same_v<decltype(m - a), mat_a>);
        static_assert(std::is_same_v<decltype(m * a), mat_a>);
        static_assert(std::is_same_v<decltype(m / a), mat_a>);
        static_assert(std::is_same_v<decltype(m + m), mat>);
        static_assert(std::is_same_v<decltype(m * 2), mat>);
        static_assert(am[0] == 11 && am[1] == 22 && am[2] == 33);
        static_assert(ma[0] == 11 && ma[1] == 22 && ma[2] == 33);

        REQUIRE((m - a)[2] == 27);
        REQUIRE((m * a)[1] == 40);
        REQUIRE((m / a)[2] == 10);
    }
    SECTION("compound assignment")
    {
        mat_a a{ 1, 2, 3 };
        const mat m{ 2, 3, 4 };

        REQUIRE(&(a *= m) == &a);
        REQUIRE(a == mat_a{ 2, 6, 12 });
        a += m;
        REQUIRE(a == mat_a{ 4, 9, 16 });
        a -= m;
        a /= m;
        REQUIRE(a == mat_a{ 1, 2, 3 });

        mat n{ 1, 1, 1 };
        const mat_a w{ 5, 6, 7 };

        static_assert(std::is_same_v<decltype(n *= w), mat&>);
        n *= w;
        REQUIRE(n == mat{ 5, 6, 7 });
        n += w;
        REQUIRE(n == mat{ 10, 12, 14 });
    }
    SECTION("comparison")
    {
        constexpr mat_a a{ 1, 2, 3 };
        constexpr mat m{ 1, 2, 3 }, n{ 1, 2, 4 };

        static_assert(a == m && m == a);
        static_assert(a != n && n != a);
        static_assert(!(a != m) && !(m != a));

        using matf = dsp::matrix<float, 3>;
        using matf_a = dsp::detail::matrix<tag_a, float, 3>;

        const matf_a af{ 1.0F, 2.0F, 3.0F };
        const matf mf{ 1.05F, 2, 3 };

        REQUIRE(dsp::detail::epsilon_equal(af, mf, 0.1F));
        REQUIRE(dsp::detail::epsilon_equal(mf, af, 0.1F));
        REQUIRE(!dsp::detail::epsilon_equal(af, mf, 0.01F));
    }
    SECTION("distinct tags don't mix")
    {
        static_assert(can_add<mat_a, mat> && can_add<mat, mat_a> && can_add<mat_a, mat_a>);
        static_assert(!can_add<mat_a, mat_b> && !can_add<mat_b, mat_a>);

        static_assert(can_assign<mat_a, mat> && can_assign<mat, mat_a>);
        static_assert(!can_assign<mat_a, mat_b> && !can_assign<mat_b, mat_a>);

        static_assert(can_eq<mat_a, mat> && can_eq<mat, mat_a>);
        static_assert(!can_eq<mat_a, mat_b> && !can_eq<mat_b, mat_a>);
        static_assert(can_ne<mat_a, mat> && can_ne<mat, mat_a>);
        static_assert(!can_ne<mat_a, mat_b> && !can_ne<mat_b, mat_a>);

        static_assert(can_epsilon_equal<mat_a, mat> && can_epsilon_equal<mat, mat_a>);
        static_assert(!can_epsilon_equal<mat_a, mat_b>);
        static_assert(!can_epsilon_equal<mat, dsp::matrix<int, 4>>);
    }
}
