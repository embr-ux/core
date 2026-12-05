#include <catch2/catch_all.hpp>

#include <string_view>

#include <embr/mem/v1/pool.hpp>
#include <embr/mem/v1/block.h>

#include <embr/ux/property.h>

using namespace embr::ux;

namespace embr { namespace ux { namespace props {

inline constexpr const char age[] = "age";
inline constexpr const char volume[] = "volume";
inline constexpr const char exp4[] = "exp4";
inline constexpr const char age_dup[] = "age";

template <>
struct traits<age> : traits_base { typedef int type; };

template <>
struct traits<volume> : traits_base
{
    typedef float type;
    static constexpr rfc has_from = rfc::should_not;
};

// Helper macros to basically do what you see above.  'traits' and therefore these
// macros MUST live in embr::ux::props
EMBR_UX_PROPERTY(title, std::string_view)

template <>
struct traits<exp4> : simple_traits<std::string_view, rfc2119::should_not> {};

// This variant is just for human readability and has no direct effect on functionality
EMBR_UX_NAMED_PROPERTY(exp6, "embr.ux.exp6", const char*)

}}}

namespace foreign {

inline constexpr const char exp7[] = "exp7";

}

// Rules permit global-level specialization like this
// Specializing from inside 'foreign' unfortunately is not possible
// Do this when you really want the property variable name (exp7) to live somewhere
// other than embr::ux::props
template <>
struct embr::ux::props::traits<foreign::exp7> :
    simple_traits<char, rfc2119::must_not> {};

template <>
struct embr::ux::props::traits<props::age_dup> : traits_base { typedef char type; };

using namespace props;
using pool_type = embr::mem::v1::layer1::pool<2048, 8>;

// Proof that constexpr inline char[] indeed maintains different pointers and specializes
// to different classes
static_assert(std::is_same<property::property<age>::value_type, int>::value, "");
static_assert(std::is_same<property::property<age_dup>::value_type, char>::value, "");
static_assert(property::property<age>::name != property::property<age_dup>::name, "");

// With RTTI, changed has a virtual destructor and therefore isn't constexpr-able
#ifndef __cpp_rtti
static_assert(property::changed<foreign::exp7>(1).to == 1, "");
static_assert(property::changed<age>(1, 2).from == 1, "");
static_assert(property::changed<age>(1, 2).to == 2, "");
#endif
static_assert(property::changed<volume>::traits::has_from <= rfc2119::should_not, "");

template <class Pool, Pool* pool = nullptr>
class test_bag : public property::provider<Pool, pool>
{
    using base_type = property::provider<Pool, pool>;

    int age_{};
    property::property<volume> volume_{};
    property::property<foreign::exp7> exp7_{};
    // string_view is optional here, but useful if you'd like to be explicit and
    // property compile-time checks that it matches 'type'
    property::property<title, std::string_view> title_{"hello"};

public:
    using base_type::base_type;

    // If you feel like treating a plain old member variable as a property, you
    // assign it this way.  Always notifies, even if value is unchanged
    void age_set(int v)
    {
        base_type::template set<age>(age_, v);
    }

    // Same, but only when the value differs
    void age_update(int v)
    {
        base_type::template update<age>(age_, v);
    }

    // When your member variable is a formal property, you set it this way
    void volume_set(float v)
    {
        base_type::set(volume_, v);
    }

    // 'from' is unsupported for this one, so it is notified without it
    void exp7_set(char v)
    {
        base_type::set(exp7_, v);
    }

    // Variable was already assigned by someone else.  Only permitted for properties
    // whose 'from' is optional
    void volume_notify(float v)
    {
        base_type::template changed<volume>(v);
    }

    int age_get() const { return age_; }
    float volume_get() const { return volume_; }
    char exp7_get() const { return exp7_; }

    // Low level way of setting the property.  Generally you won't use this
    void title_set(std::string_view v)
    {
        title_.set(this, v);
    }

    std::string_view title_get() const { return title_; }
};

static pool_type global_pool;

TEST_CASE("property", "[ux][property]")
{
    pool_type pool;
    property::provider<pool_type> pp(&pool);
    int counter = 0;
    property::changed<age> c(5, 10);
    property::changed<volume> c4(7);
    property::changed<title> c6("from", "to");
    property::internal::changed<props::traits<age>, true> c7(1, 2);

    SECTION("changed")
    {
        REQUIRE(c.to == 10);
        REQUIRE(c.from == 5);
        REQUIRE(c.invariant());
        REQUIRE(c.name == age);
        REQUIRE(!c4.from.has_value());
        REQUIRE(c4.to == 7);
        REQUIRE(c6.from == "from");
        REQUIRE(c7.to == 2);

        const property::changed<>& generic = c;

        REQUIRE(generic.cast_if<age>() == &c);
        REQUIRE(generic.cast_if<volume>() == nullptr);
        REQUIRE(generic.cast_if<age_dup>() == nullptr);
        REQUIRE(property::cast<age>(generic).to == 10);

        // Specialized copy from generic
        property::changed<age> c8(generic);

        REQUIRE(c8.to == 10);

#ifdef __cpp_rtti
        REQUIRE(dynamic_cast<const property::changed<age>*>(&generic) != nullptr);
        REQUIRE(dynamic_cast<const property::changed<volume>*>(&generic) == nullptr);
#endif
    }
    SECTION("invoke_if")
    {
        const property::changed<>& generic = c;
        int to = 0;

        REQUIRE(property::invoke_if<age>(generic, [&](const property::changed<age>& v)
        {
            to = v.to;
        }));
        REQUIRE(to == 10);

        REQUIRE(!property::invoke_if<volume>(generic, [&](const property::changed<volume>&)
        {
            to = -1;
        }));
        REQUIRE(to == 10);
    }
    SECTION("provider")
    {
        pp.property_changed += [&](const property::changed<>& changed)
        {
            ++counter;

            if(changed.name == age)
            {
                const property::changed<age>* c3 = changed.cast_if<age>();

                REQUIRE(c3 != nullptr);
                REQUIRE(c3->to == 10);
                REQUIRE(c3->invariant());

                ++counter;
            }
        };

        pp.property_changed.invoke(c);
        pp.property_changed.invoke(c4);

        REQUIRE(counter == 3);
    }
    SECTION("test bag")
    {
        test_bag<pool_type> bag(&pool);
        using handle_type = decltype(bag)::handle_type;
        int from = -1, to = -1;
        float volume_to = -1;
        std::string_view name;
        bool volume_from = true;

        bag.property_changed += [&](const property::changed<>&) { counter += 10; };

        handle_type handle = bag.property_changed.push_back(
            [&](const property::changed<>& changed)
        {
            name = changed.name;
            ++counter;

            property::invoke_if<age>(changed, [&](const property::changed<age>& v)
            {
                from = v.from;
                to = v.to;
            });
            property::invoke_if<volume>(changed, [&](const property::changed<volume>& v)
            {
                volume_to = v.to;
                volume_from = v.from.has_value();
            });
        });

        bag.age_set(1);

        REQUIRE(counter == 11);
        REQUIRE(bag.age_get() == 1);
        REQUIRE(from == 0);
        REQUIRE(to == 1);
        REQUIRE(name == age);

        // Same value: update doesn't notify, set does
        bag.age_update(1);

        REQUIRE(counter == 11);

        bag.age_set(1);

        REQUIRE(counter == 22);
        counter = 11;

        bag.volume_set(2.5F);

        REQUIRE(counter == 22);
        REQUIRE(bag.volume_get() == 2.5F);
        REQUIRE(volume_to == 2.5F);
        // volume 'from' is optional, and the provider does supply it
        REQUIRE(volume_from);

        bag.volume_notify(7);

        REQUIRE(counter == 33);
        REQUIRE(volume_to == 7);
        // no 'from' known for a bare notification
        REQUIRE(!volume_from);

        bag.title_set("world");

        REQUIRE(bag.title_get() == "world");
        REQUIRE(counter == 44);

        bag.exp7_set('a');

        REQUIRE(bag.exp7_get() == 'a');
        REQUIRE(counter == 55);

        bag.property_changed.erase(handle);
        bag.age_set(2);

        REQUIRE(counter == 65);
    }
    SECTION("global pool")
    {
        test_bag<pool_type, &global_pool> bag;

        bag.property_changed += [&](const property::changed<>&) { ++counter; };

        bag.age_update(3);
        bag.age_update(3);

        REQUIRE(counter == 1);
    }
}
