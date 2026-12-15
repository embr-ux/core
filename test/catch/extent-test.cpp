#include <embr/ux/detail/extent.h>
#include <embr/dsp/v1/matrix.h>

#include <catch2/catch_all.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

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

// Test local: V's size_tag extent from its own base, else a constexpr static
// size(), else dynamic
namespace extent_of_helpers {

using detail::extent;
using detail::size_tag;

template <size_t N>
extent<N, size_tag> size_extent_base(const extent<N, size_tag>*);

template <class V, class = void>
struct extent_of_size
{
    using type = extent<size_t(-1), size_tag>;
};

template <class V>
struct extent_of_size<V, std::void_t<std::integral_constant<size_t, V::size()>>>
{
    using type = extent<V::size(), size_tag>;
};

template <class V, class = void>
struct extent_of_impl : extent_of_size<V> {};

template <class V>
struct extent_of_impl<V, std::void_t<decltype(size_extent_base(std::declval<V*>()))>>
{
    using type = decltype(size_extent_base(std::declval<V*>()));
};

template <class V>
using extent_of_t = typename extent_of_impl<std::remove_cv_t<std::remove_reference_t<V>>>::type;

}

namespace {

using size_extent_dynamic = detail::extent<size_t(-1), detail::size_tag>;

// extent_of branch 1: own size_tag base, fixed and dynamic.  Base wins over size()
struct with_fixed_base : detail::extent<size_t(3), detail::size_tag>
{
    constexpr with_fixed_base() : detail::extent<size_t(3), detail::size_tag>(3) {}
    static constexpr size_t size() { return 99; }
};

struct with_dynamic_base : size_extent_dynamic
{
    constexpr with_dynamic_base(size_t n) : size_extent_dynamic(n) {}
};

// A non size_tag base doesn't count
struct with_other_base : detail::extent<size_t(3)>
{
    constexpr with_other_base() : detail::extent<size_t(3)>(3) {}
};

// Branch 2: constexpr static size()
struct sized { static constexpr size_t size() { return 4; } };

// Branch 3: runtime size() only
struct runtime_sized { size_t n_; size_t size() const { return n_; } };

}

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
    SECTION("extent_of")
    {
        using std::is_same_v;
        using extent_of_helpers::extent_of_t;
        using detail::size_tag;

        static_assert(is_same_v<extent_of_t<with_fixed_base>, detail::extent<size_t(3), size_tag>>);
        static_assert(extent_of_t<const with_fixed_base&>::value() == 3);
        static_assert(is_same_v<extent_of_t<with_dynamic_base>, size_extent_dynamic>);

        static_assert(is_same_v<extent_of_t<sized>, detail::extent<size_t(4), size_tag>>);
        static_assert(extent_of_t<volatile sized>::value() == 4);
        static_assert(is_same_v<extent_of_t<embr::dsp::matrix<int, 5>>, detail::extent<size_t(5), size_tag>>);
        static_assert(extent_of_t<const embr::dsp::matrix<float, 2>&>::value() == 2);

        static_assert(is_same_v<extent_of_t<runtime_sized>, size_extent_dynamic>);
        static_assert(is_same_v<extent_of_t<with_other_base>, size_extent_dynamic>);
        static_assert(is_same_v<extent_of_t<int>, size_extent_dynamic>);

        const runtime_sized v{ 6 };
        const extent_of_t<runtime_sized> e(v.size());
        REQUIRE(e.value() == 6);

        constexpr with_dynamic_base b(7);
        static_assert(static_cast<const size_extent_dynamic&>(b).value() == 7);
    }
}
