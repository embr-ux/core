#include <embr/ux/sequencer/queue.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux;
using namespace std::chrono_literals;

// 06DEC26 MB TODO: Somehow none of the usual string-izing tricks are working here for unit/duration conversion.
// neither operator<< or StringMaker seem happy.

TEST_CASE("sequencer")
{
    using namespace sequencer;

    int counter = 0;
    sequencer::queue q;

    q.emplace(10ms, [&](auto){ ++counter; });
    q.emplace(20ms, [&](auto){ counter += 2; });
    q.emplace(50ms, [&](context* ctx)
    {
        ctx->due += 50ms;
        counter += 3;
    });

    REQUIRE(q.empty() == false);
    REQUIRE(q.top().due == estd::chrono::milliseconds(10));

    q.poll_one(10ms);
    q.poll_one(15ms);

    REQUIRE(counter == 1);

    q.poll_one(20ms);

    REQUIRE(counter == 3);

    q.poll_one(40ms);

    REQUIRE(counter == 3);

    q.poll_one(50ms);

    REQUIRE(counter == 6);

    q.poll_one(100ms);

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
        if(++*calls == 1)   ctx->due += 10ms;
    }
};

int counted::alive = 0;

}

TEST_CASE("sequencer: destruction")
{

    int calls = 0;
    sequencer::queue q;

    q.emplace(10ms, counted(&calls));
    q.emplace(30ms, counted(&calls));

    REQUIRE(counted::alive == 2);

    q.poll_one(10ms);     // Requeued at 20ms

    REQUIRE(calls == 1);
    REQUIRE(counted::alive == 2);

    q.poll_one(20ms);     // Done, popped

    REQUIRE(calls == 2);
    REQUIRE(counted::alive == 1);

    q.poll_one(30ms);

    REQUIRE(calls == 3);
    REQUIRE(counted::alive == 0);
    REQUIRE(q.empty());
}
