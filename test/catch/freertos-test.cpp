#include <catch2/catch_all.hpp>

#include <embr/ux/service.h>

// esp-idf catch2 project enables embr's global gc pool specifically so that
// these aliases get exercised
#if ESP_PLATFORM && !FEATURE_EMBR_GLOBAL_GC
#error "CONFIG_EMBR_GLOBAL_GC_STORAGE_SZ expected to be enabled for this test"
#endif

#if FEATURE_EMBR_GLOBAL_GC

using namespace embr::ux;

namespace embr { namespace ux { namespace props {

EMBR_UX_PROPERTY(freertos_level, int)

}}}

class freertos_bag : public property::freertos::provider
{
    property::property<props::freertos_level> level_;

public:
    void level(int v) { set(level_, v); }
};

class freertos_service : public freertos::service
{
public:
    freertos_service() : freertos::service("freertos") {}

    void start() { state(Running); }
};

TEST_CASE("freertos aliases", "[ux][property][freertos]")
{
    int counter = 0;

    SECTION("provider")
    {
        freertos_bag bag;

        bag.property_changed += [&](const property::changed<>& c)
        {
            if(c.cast_if<props::freertos_level>()) ++counter;
        };

        bag.level(1);
        bag.level(1);
        bag.level(2);

        REQUIRE(counter == 2);
    }
    SECTION("service")
    {
        freertos_service s;

        s.property_changed += [&](const property::changed<>&) { ++counter; };

        s.start();

        REQUIRE(is_started(s));
        REQUIRE(counter == 1);
    }
}

#endif
