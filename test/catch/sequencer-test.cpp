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

namespace {

// Counts live copies, so moved from ones count until destroyed too
struct counted
{
    static int alive;
    int* calls;

    explicit counted(int* c) : calls{c}          { ++alive; }
    counted(const counted& copy_from) : calls{copy_from.calls}  { ++alive; }
    counted(counted&& move_from) : calls{move_from.calls}       { ++alive; }
    ~counted()                                  { --alive; }

    void operator()(embr::ux::sequencer::context* ctx)
    {
        // Requeue once, 10ms later
        if(++*calls == 1)   ctx->due += estd::chrono::milliseconds(10);
    }
};

int counted::alive = 0;

}

TEST_CASE("sequencer: destruction")
{
    using ms = estd::chrono::milliseconds;

    int calls = 0;
    sequencer::queue q;

    q.emplace(ms(10), counted(&calls));
    q.emplace(ms(30), counted(&calls));

    REQUIRE(counted::alive == 2);

    q.poll_one(ms(10));     // Requeued at 20ms

    REQUIRE(calls == 1);
    REQUIRE(counted::alive == 2);

    q.poll_one(ms(20));     // Done, popped

    REQUIRE(calls == 2);
    REQUIRE(counted::alive == 1);

    q.poll_one(ms(30));

    REQUIRE(calls == 3);
    REQUIRE(counted::alive == 0);
    REQUIRE(q.empty());
}
