#include <embr/ux/detail/extent.h>
#include <embr/dsp/v1/matrix.h>

#include <catch2/catch_all.hpp>

#include <type_traits>

using namespace embr::ux;

namespace {

using fixed = detail::extent<int, 8>;
using dynamic = detail::extent<int, -1>;

struct width_tag {};
struct height_tag {};

// Two fixed bases with the same T and v, told apart by Tag
struct tagged :
    detail::extent<int, 8, width_tag>,
    detail::extent<int, 8, height_tag>
{
    constexpr tagged() :
        detail::extent<int, 8, width_tag>(8),
        detail::extent<int, 8, height_tag>(8)
    {}

    int stride = 0;
};

struct plain { int stride = 0; };

using size_extent_dynamic = detail::extent<std::size_t, std::size_t(-1), detail::size_tag>;

// extent_of branch 1: own size_tag base, fixed and dynamic.  Base wins over size()
struct with_fixed_base : detail::extent<std::size_t, 3, detail::size_tag>
{
    constexpr with_fixed_base() : detail::extent<std::size_t, 3, detail::size_tag>(3) {}
    static constexpr std::size_t size() { return 99; }
};

struct with_dynamic_base : size_extent_dynamic
{
    constexpr with_dynamic_base(std::size_t n) : size_extent_dynamic(n) {}
};

// A non size_tag base doesn't count
struct with_other_base : detail::extent<std::size_t, 3>
{
    constexpr with_other_base() : detail::extent<std::size_t, 3>(3) {}
};

// Branch 2: constexpr static size()
struct sized { static constexpr std::size_t size() { return 4; } };

// Branch 3: runtime size() only
struct runtime_sized { std::size_t n_; std::size_t size() const { return n_; } };


}

TEST_CASE("extent")
{
    SECTION("fixed")
    {
        static_assert(fixed::value() == 8);
        static_assert(std::is_empty_v<fixed>);

        constexpr fixed f(8);
        static_assert(f.value() == 8);

        // Empty bases add nothing
        static_assert(sizeof(tagged) == sizeof(plain));
    }
    SECTION("dynamic")
    {
        static_assert(!std::is_empty_v<dynamic>);

        constexpr dynamic d(42);
        static_assert(d.value() == 42);

        dynamic r(7);
        REQUIRE(r.value() == 7);
    }
    SECTION("tag")
    {
        constexpr tagged t;
        static_assert(static_cast<const detail::extent<int, 8, width_tag>&>(t).value() == 8);
        static_assert(static_cast<const detail::extent<int, 8, height_tag>&>(t).value() == 8);
        static_assert(!std::is_same_v<
            detail::extent<int, 8, width_tag>,
            detail::extent<int, 8, height_tag>>);
    }
    SECTION("extent_of")
    {
        using std::is_same_v;
        using detail::extent_of_t;
        using detail::size_tag;

        static_assert(is_same_v<extent_of_t<with_fixed_base>, detail::extent<std::size_t, 3, size_tag>>);
        static_assert(extent_of_t<const with_fixed_base&>::value() == 3);
        static_assert(is_same_v<extent_of_t<with_dynamic_base>, size_extent_dynamic>);

        static_assert(is_same_v<extent_of_t<sized>, detail::extent<std::size_t, 4, size_tag>>);
        static_assert(extent_of_t<volatile sized>::value() == 4);
        static_assert(is_same_v<extent_of_t<embr::dsp::matrix<int, 5>>, detail::extent<std::size_t, 5, size_tag>>);

        static_assert(is_same_v<extent_of_t<runtime_sized>, size_extent_dynamic>);
        static_assert(is_same_v<extent_of_t<with_other_base>, size_extent_dynamic>);
        static_assert(is_same_v<extent_of_t<int>, size_extent_dynamic>);

        const runtime_sized v{ 6 };
        const extent_of_t<runtime_sized> e(v.size());
        REQUIRE(e.value() == 6);

        constexpr with_dynamic_base b(7);
        static_assert(static_cast<const size_extent_dynamic&>(b).value() == 7);
    }
    SECTION("fixed_extent_v")
    {
        static_assert(embr::dsp::detail::fixed_extent_v<embr::dsp::matrix<int, 5>> == 5);
        static_assert(embr::dsp::detail::fixed_extent_v<const embr::dsp::matrix<float, 2>&> == 2);
        static_assert(embr::dsp::detail::fixed_extent_v<int> == 0);
        static_assert(embr::dsp::detail::fixed_extent_v<runtime_sized> == 0);
    }
}
