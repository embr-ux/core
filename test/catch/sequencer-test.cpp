#include <embr/ux/sequencer/queue.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux;

// 06DEC26 MB TODO: Somehow none of the usual string-izing tricks are working here for unit/duration converstion.
// neither operator<< or StringMaker seem happy.

TEST_CASE("sequencer")
{
    using namespace sequencer;

    int counter = 0;
    sequencer::queue q;
    //using tp = typename sequencer::queue::time_point;
    using ms = estd::chrono::milliseconds;

    q.emplace(ms(10), [&](auto){ ++counter; });
    q.emplace(ms(20), [&](auto){ counter += 2; });
    q.emplace(ms(50), [&](context* ctx)
    {
        ctx->due += ms(50);
        counter += 3;
    });

    REQUIRE(q.empty() == false);
    REQUIRE(q.top().due == ms(10));

    q.poll_one(ms(10));
    q.poll_one(ms(15));

    REQUIRE(counter == 1);

    q.poll_one(ms(20));

    REQUIRE(counter == 3);

    q.poll_one(ms(40));

    REQUIRE(counter == 3);

    q.poll_one(ms(50));

    REQUIRE(counter == 6);

    q.poll_one(ms(100));

    REQUIRE(counter == 9);

    //REQUIRE(q.empty());
}
