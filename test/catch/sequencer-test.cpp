#include <embr/ux/sequencer/queue.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux;

// 06DEC26 MB TODO: Somehow none of the usual string-izing tricks are working here for unit/duration converstion.
// neither operator<< or StringMaker seem happy.

TEST_CASE("sequencer")
{
    sequencer::queue q;
    //using tp = typename sequencer::queue::time_point;
    using ms = estd::chrono::milliseconds;

    q.emplace(ms(10), []{});

    REQUIRE(q.empty() == false);
    REQUIRE(q.top().due == ms(10));
}
