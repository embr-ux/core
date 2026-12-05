#include <catch2/catch_all.hpp>

#include <embr/mem/v1/pool.hpp>
#include <embr/mem/v1/block.h>

#include <embr/ux/service.h>

using namespace embr::ux;

using pool_type = embr::mem::v1::layer1::pool<2048, 8>;

class test_service : public service<pool_type>
{
    using base_type = service<pool_type>;

public:
    explicit test_service(pool_type* pool) : base_type("test", pool) {}

    void start()
    {
        state(Starting);
        state(Running);
    }

    void stop()
    {
        state(Stopping);
        state(Finished);
    }
};

TEST_CASE("service", "[ux][service]")
{
    pool_type pool;
    test_service s(&pool);

    using changed_type = property::changed<props::service_state>;
    int counter = 0;
    int from = -1, to = -1;

    s.property_changed += [&](const property::changed<>& changed)
    {
        property::invoke_if<props::service_state>(changed, [&](const changed_type& c)
        {
            ++counter;
            from = c.from;
            to = c.to;
        });
    };

    REQUIRE(std::string_view(s.name()) == "test");
    REQUIRE(s.substate() == test_service::Unstarted);
    REQUIRE(s.state() == test_service::Stopped);
    REQUIRE(!is_started(s));

    SECTION("start/stop")
    {
        s.start();

        REQUIRE(counter == 2);
        REQUIRE(from == test_service::Starting);
        REQUIRE(to == test_service::Running);
        REQUIRE(s.substate() == test_service::Running);
        REQUIRE(s.state() == test_service::Started);
        REQUIRE(is_started(s));

        s.stop();

        REQUIRE(counter == 4);
        REQUIRE(from == test_service::Stopping);
        REQUIRE(to == test_service::Finished);
        REQUIRE(s.state() == test_service::Stopped);
        REQUIRE(!is_started(s));
    }
    SECTION("unchanged state is not announced")
    {
        s.start();
        s.start();

        REQUIRE(counter == 4);
    }
}
