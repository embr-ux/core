#include <embr/ux/detail/extent.h>

#include <catch2/catch_all.hpp>

#include <cstddef>
#include <type_traits>

using namespace embr::ux;

namespace {

using fixed = detail::extent<8>;
using dynamic = detail::extent<-1>;

struct width_tag {};
struct height_tag {};

// Two fixed bases with the same v, told apart by Tag
struct tagged :
    detail::extent<8, width_tag>,
    detail::extent<8, height_tag>
{
    constexpr tagged() :
        detail::extent<8, width_tag>(8),
        detail::extent<8, height_tag>(8)
    {}

    int stride = 0;
};

struct plain { int stride = 0; };

// A Tag whose dynamic sentinel is 0 rather than T(-1)
struct zero_dynamic_tag {};

}

template <class T>
struct embr::ux::detail::extent_traits<zero_dynamic_tag, T>
{
    static constexpr T dynamic() { return T(0); }
};

TEST_CASE("extent")
{
    SECTION("fixed")
    {
        static_assert(fixed::value() == 8);
        static_assert(std::is_same_v<fixed::value_type, int>);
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

        // value type follows v
        static_assert(!std::is_empty_v<detail::extent<int16_t(-1)>>);
        static_assert(std::is_same_v<detail::extent<int16_t(-1)>::value_type, int16_t>);
    }
    SECTION("tag")
    {
        constexpr tagged t;
        static_assert(static_cast<const detail::extent<8, width_tag>&>(t).value() == 8);
        static_assert(static_cast<const detail::extent<8, height_tag>&>(t).value() == 8);
        static_assert(!std::is_same_v<
            detail::extent<8, width_tag>,
            detail::extent<8, height_tag>>);
    }
    SECTION("extent_traits")
    {
        // Specialized on Tag alone: 0 is dynamic, -1 is fixed
        static_assert(!std::is_empty_v<detail::extent<0, zero_dynamic_tag>>);
        static_assert(std::is_empty_v<detail::extent<-1, zero_dynamic_tag>>);
        static_assert(detail::extent<-1, zero_dynamic_tag>::value() == -1);

        constexpr detail::extent<0, zero_dynamic_tag> z(5);
        static_assert(z.value() == 5);
    }
}
