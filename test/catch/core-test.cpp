#include <embr/ux/fwd.h>

#include <catch2/catch_all.hpp>

#include <cstring>

using namespace embr;

TEST_CASE("core")
{
    REQUIRE(std::strcmp(ux::name(), "embr::ux") == 0);
}
