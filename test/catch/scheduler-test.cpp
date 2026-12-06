#include <embr/ux/scheduler.h>

#include <catch2/catch_all.hpp>

#include <vector>

using namespace embr::ux::scheduler;

namespace {

// Single threaded, simulated clock.  wait() jumps the clock to whatever was
// last armed, so each run_once() is fully deterministic.  When nothing is
// armed the clock stays put, which stands in for a spurious or notify wake
template <class... Pullers>
class sim_context : public context<sim_context<Pullers...>, Pullers...>
{
    using base_type = context<sim_context<Pullers...>, Pullers...>;

public:
    time_type clock = 1;
    time_type armed = 0;
    std::vector<time_type> arms;

    explicit sim_context(Pullers&... pullers) : base_type(pullers...) {}

    time_type now() const { return clock; }

    void arm(time_type next)
    {
        armed = next;
        arms.push_back(next);
    }

    void wait()
    {
        if(armed != 0) clock = armed;
    }
};

// Stops itself after 3 pulls
struct test_periodic : periodic
{
    std::vector<time_type> runs;

    test_periodic() : periodic(1000) {}

    void pull(time_type now)
    {
        runs.push_back(now);
        if(runs.size() == 3) stop();
    }
};

// Reschedules itself once, 700 ticks after its first pull
struct test_one_shot : one_shot
{
    std::vector<time_type> runs;
    std::vector<time_type> next_in_pull;

    void pull(time_type now)
    {
        next_in_pull.push_back(next());
        runs.push_back(now);
        if(runs.size() == 1) schedule(now + 700);
    }
};

// Records the gap since its previous run, or zero on its first run
struct test_opportunistic : opportunistic
{
    std::vector<time_type> gaps;

    void pull(time_type now)
    {
        gaps.push_back(last_run() == 0 ? 0 : now - last_run());
    }
};

}

TEST_CASE("scheduler")
{
    test_periodic p;
    test_one_shot s;
    test_opportunistic o;

    sim_context<test_periodic, test_one_shot, test_opportunistic> ctx(p, s, o);

    SECTION("election")
    {
        // All asleep
        REQUIRE(ctx.elect() == 0);

        s.schedule(2500);
        REQUIRE(ctx.elect() == 2500);

        // Smallest nonzero wins, opportunistic's zero never does
        p.start(ctx.now());
        REQUIRE(p.next() == 1001);
        REQUIRE(ctx.elect() == 1001);

        p.stop();
        REQUIRE(ctx.elect() == 2500);

        s.cancel();
        REQUIRE(ctx.elect() == 0);
    }
    SECTION("loop")
    {
        p.start(ctx.now());
        s.schedule(2500);

        ctx.arm(ctx.elect());

        for(int i = 0; i < 5; ++i)
            ctx.run_once();

        SECTION("periodic advance and stop")
        {
            REQUIRE(p.runs == std::vector<time_type>{ 1001, 2001, 3001 });
            REQUIRE(p.next() == 0);
        }
        SECTION("one-shot self reschedule")
        {
            REQUIRE(s.runs == std::vector<time_type>{ 2500, 3200 });
            // next is cleared before pull runs
            REQUIRE(s.next_in_pull == std::vector<time_type>{ 0, 0 });
            REQUIRE(s.next() == 0);
        }
        SECTION("opportunistic gap")
        {
            REQUIRE(o.gaps == std::vector<time_type>{ 0, 1000, 499, 501, 199 });
            REQUIRE(o.last_run() == 3200);
        }
        SECTION("arm sequence")
        {
            REQUIRE(ctx.arms == std::vector<time_type>{ 1001, 2001, 2500, 3001, 3200, 0 });
        }
        SECTION("spurious wake")
        {
            // Nothing armed, so only opportunistic runs, measuring the gap
            ctx.clock += 123;
            ctx.run_once();

            REQUIRE(p.runs.size() == 3);
            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back() == 123);
            REQUIRE(ctx.armed == 0);
        }
        SECTION("cancel")
        {
            s.schedule(ctx.now() + 500);
            s.cancel();
            REQUIRE(ctx.elect() == 0);

            ctx.clock += 1000;
            ctx.run_once();

            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back() == 1000);
        }
    }
}
