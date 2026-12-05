#include <embr/ux/fwd.h>
#include <embr/version.h>

#include <catch2/catch_all.hpp>

#include <cstring>

using namespace embr;

TEST_CASE("core")
{
    REQUIRE(std::strcmp(ux::name(), "embr::ux") == 0);

    SECTION("embr dependency")
    {
        REQUIRE(EMBR_VER_MAJOR == 0);
        REQUIRE(EMBR_VER_MINOR >= 4);
    }
}
