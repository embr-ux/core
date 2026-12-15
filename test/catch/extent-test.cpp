#include <embr/ux/detail/extent.h>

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
}
