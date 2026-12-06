#include <embr/ux/sequencer/queue.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux;

TEST_CASE("sequencer")
{
    sequencer::queue q;

    q.emplace([]{});

    REQUIRE(q.empty() == false);
    REQUIRE(q.top().due.count() == 0);
}