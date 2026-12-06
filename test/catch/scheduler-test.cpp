#include <embr/ux/scheduler.h>

#include <catch2/catch_all.hpp>

#include <functional>
#include <vector>

using namespace embr::ux::scheduler;

namespace {

// Microseconds since the clock's epoch
constexpr time_type us(std::int64_t count)
{
    return time_type(duration_type(count));
}

// Single threaded, simulated clock.  wait() jumps the clock to whatever was
// last armed, so each pass is fully deterministic.  When nothing is armed the
// clock stays put, which stands in for a spurious or notify wake
struct sim_timer
{
    time_type clock = us(1);
    time_type armed{};
    std::vector<time_type> arms;

    time_type now() const { return clock; }

    void arm(time_type next)
    {
        armed = next;
        arms.push_back(next);
    }

    void wait()
    {
        if(armed != time_type()) clock = armed;
    }
};

// Stops itself after 3 polls
struct test_periodic : periodic
{
    std::vector<time_type> runs;

    test_periodic() : periodic(duration_type(1000)) {}

    void poll(time_type now)
    {
        runs.push_back(now);
        if(runs.size() == 3) stop();
    }
};

// Reschedules itself once, 700 us after its first poll
struct test_one_shot : one_shot
{
    std::vector<time_type> runs;
    std::vector<time_type> next_in_poll;

    void poll(time_type now)
    {
        next_in_poll.push_back(next());
        runs.push_back(now);
        if(runs.size() == 1) schedule(now + duration_type(700));
    }
};

// Records the gap since its previous run, or zero on its first run
struct test_opportunistic : opportunistic
{
    std::vector<duration_type> gaps;

    void poll(time_type now)
    {
        gaps.push_back(last_run() == time_type() ? duration_type(0) : now - last_run());
    }
};

std::vector<std::int64_t> counts(const std::vector<time_type>& times)
{
    std::vector<std::int64_t> result;

    for(const time_type& t : times)
        result.push_back(t.time_since_epoch().count());

    return result;
}

std::vector<std::int64_t> counts(const std::vector<duration_type>& durations)
{
    std::vector<std::int64_t> result;

    for(const duration_type& d : durations)
        result.push_back(d.count());

    return result;
}

using ints = std::vector<std::int64_t>;

}

TEST_CASE("scheduler")
{
    test_periodic p;
    test_one_shot s;
    test_opportunistic o;

    context<sim_timer> ctx;
    sim_timer& timer = ctx.timer();

    // The caller's loop body: caller owns the pollers and feeds them one at a time
    const std::function<void()> pass = [&]()
    {
        ctx.begin();
        ctx.poll(p);
        ctx.poll(s);
        ctx.poll(o);
        ctx.end();
    };

    SECTION("time_type")
    {
        // Zero, the epoch, is what asleep reads as
        REQUIRE(time_type() == us(0));
        REQUIRE(us(1000) < us(2000));
        REQUIRE(us(1000) + duration_type(500) == us(1500));
        REQUIRE((us(2500) - us(1000)).count() == 1500);
    }
    SECTION("begin")
    {
        REQUIRE(ctx.begin() == us(1));
        REQUIRE(ctx.next() == time_type());

        // Forgets the previous election
        s.schedule(us(2500));
        ctx.poll(s);
        REQUIRE(ctx.next() == us(2500));

        timer.clock = us(5);
        REQUIRE(ctx.begin() == us(5));
        REQUIRE(ctx.next() == time_type());
    }
    SECTION("election")
    {
        ctx.begin();

        // All asleep
        ctx.poll(p);
        ctx.poll(s);
        ctx.poll(o);
        REQUIRE(ctx.next() == time_type());

        // Smallest wins whatever order they are fed in, opportunistic's zero
        // never does
        s.schedule(us(2500));
        p.start(timer.now());
        REQUIRE(p.next() == us(1001));

        ctx.begin();
        ctx.poll(s);
        ctx.poll(o);
        ctx.poll(p);
        REQUIRE(ctx.next() == us(1001));

        p.stop();
        ctx.begin();
        ctx.poll(p);
        ctx.poll(s);
        REQUIRE(ctx.next() == us(2500));

        s.cancel();
        ctx.begin();
        ctx.poll(s);
        REQUIRE(ctx.next() == time_type());
    }
    SECTION("end arms the election")
    {
        s.schedule(us(2500));
        p.start(timer.now());

        pass();
        REQUIRE(timer.armed == us(1001));

        // Not fed this pass, so not part of the election
        ctx.begin();
        ctx.poll(s);
        ctx.end();
        REQUIRE(timer.armed == us(2500));
    }
    SECTION("loop")
    {
        p.start(timer.now());
        s.schedule(us(2500));

        // First pass runs without a wait, which arms for what is scheduled
        pass();

        for(int i = 0; i < 5; ++i)
        {
            timer.wait();
            pass();
        }

        SECTION("periodic advance and stop")
        {
            REQUIRE(counts(p.runs) == ints{ 1001, 2001, 3001 });
            REQUIRE(p.next() == time_type());
        }
        SECTION("one-shot self reschedule")
        {
            REQUIRE(counts(s.runs) == ints{ 2500, 3200 });
            // next is cleared before poll runs
            REQUIRE(s.next_in_poll == std::vector<time_type>{ time_type(), time_type() });
            REQUIRE(s.next() == time_type());
        }
        SECTION("opportunistic gap")
        {
            REQUIRE(counts(o.gaps) == ints{ 0, 1000, 1000, 499, 501, 199 });
            REQUIRE(o.last_run() == us(3200));
        }
        SECTION("arm sequence")
        {
            REQUIRE(counts(timer.arms) == ints{ 1001, 2001, 2500, 3001, 3200, 0 });
        }
        SECTION("spurious wake")
        {
            // Nothing armed, so only opportunistic runs, measuring the gap
            timer.clock += duration_type(123);
            timer.wait();
            pass();

            REQUIRE(p.runs.size() == 3);
            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back().count() == 123);
            REQUIRE(timer.armed == time_type());
        }
        SECTION("cancel")
        {
            s.schedule(timer.now() + duration_type(500));
            s.cancel();

            timer.clock += duration_type(1000);
            timer.wait();
            pass();

            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back().count() == 1000);
            REQUIRE(timer.armed == time_type());
        }
    }
}
