#include <embr/ux/scheduler.h>

#include <estd/chrono.h>

#include <catch2/catch_all.hpp>

#include <functional>
#include <memory>
#include <vector>

using namespace embr::ux::scheduler;
using namespace std::chrono_literals;

namespace {

// Std style clock whose static now() reads a settable static, so each pass is
// fully deterministic
struct sim_clock
{
    using duration = estd::chrono::duration<int64_t, estd::micro>;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = estd::chrono::time_point<sim_clock, duration>;

    static constexpr bool is_steady = true;

    static inline time_point current = time_point(1us);

    static time_point now() { return current; }
};

using time_point = sim_clock::time_point;
using duration = sim_clock::duration;

constexpr time_point none = context<sim_clock>::none;

// Microseconds since the clock's epoch
constexpr time_point us(int64_t count)
{
    return time_point(duration(count));
}

// Stands in for the sleep between passes: the clock jumps to whatever the
// last pass elected.  When nothing was elected the clock stays put, which
// stands in for a spurious or notify wake
void sleep_until(time_point elected)
{
    if(elected != none) sim_clock::current = elected;
}

// Stops itself after 3 polls
struct test_periodic : periodic<sim_clock>
{
    std::vector<time_point> runs;

    test_periodic() : periodic(1000us) {}

    void poll_one(time_point now)
    {
        runs.push_back(now);
        if(runs.size() == 3) stop();
    }
};

// Reschedules itself once, 700 us after its first poll
struct test_alarm : embr::ux::scheduler::alarm<sim_clock>
{
    std::vector<time_point> runs;
    std::vector<time_point> next_in_poll;

    void poll_one(time_point now)
    {
        next_in_poll.push_back(next());
        runs.push_back(now);
        if(runs.size() == 1) schedule(now + 700us);
    }
};

// Requires both caller-owned state and a move-only argument.
struct forwarding_alarm : embr::ux::scheduler::alarm<sim_clock>
{
    void poll_one(time_point now, int& total, std::unique_ptr<int> value)
    {
        total += *value;
        schedule(now + 700us);
    }
};

#if __cpp_concepts
static_assert(Schedulable<forwarding_alarm, int&, std::unique_ptr<int>>);
static_assert(!Schedulable<forwarding_alarm>);
static_assert(!Schedulable<forwarding_alarm, const int&, std::unique_ptr<int>>);
static_assert(!Schedulable<forwarding_alarm, int&, std::unique_ptr<int>&>);
#endif

// Repeats drift-free from its due time, 500 us apart, 'count' times in all
struct test_repeat : embr::ux::scheduler::alarm<sim_clock>
{
    int count = 3;
    std::vector<time_point> runs;
    std::vector<time_point> next_in_poll;

    void poll_one(time_point now)
    {
        next_in_poll.push_back(next());
        runs.push_back(now);
        if(int(runs.size()) < count) schedule_ahead(500us);
    }
};

// Records the gap since its previous run, or zero on its first run
struct test_opportunistic : opportunistic<sim_clock>
{
    std::vector<duration> gaps;

    void poll_one(time_point now)
    {
        gaps.push_back(last_run() == none ? duration(0) : now - last_run());
    }
};

// Bare poller: only poll_one, next and due, consume and last_run come from
// poller_base
struct bare_poller : poller_base
{
    using time_point = sim_clock::time_point;

    time_point at;
    int polls = 0;

    time_point next() const { return at; }
    bool due(time_point now) const { return at != none && at <= now; }
    void poll_one(time_point) { ++polls; }
};

// Keeps its own last run, stamped from poll_one, and only declares the accessor.
// That hides poller_base's last_run mutator, so the using brings it back
struct accessor_poller : poller_base
{
    using time_point = sim_clock::time_point;
    using poller_base::last_run;

    time_point at;
    time_point stamped;

    time_point next() const { return at; }
    bool due(time_point now) const { return at != none && at <= now; }
    void consume(time_point) { at = none; }
    void poll_one(time_point now) { stamped = now; }

    time_point last_run() const { return stamped; }
};

std::vector<int64_t> counts(const std::vector<time_point>& times)
{
    std::vector<int64_t> result;

    for(const time_point& t : times)
        result.push_back(t.time_since_epoch().count());

    return result;
}

std::vector<int64_t> counts(const std::vector<duration>& durations)
{
    std::vector<int64_t> result;

    for(const duration& d : durations)
        result.push_back(d.count());

    return result;
}

using ints = std::vector<int64_t>;

}

TEST_CASE("scheduler forwards arguments only to due pollers")
{
    context<sim_clock> ctx;
    forwarding_alarm p;
    p.schedule(us(100));
    int total = 3;
    auto value = std::make_unique<int>(4);

    sim_clock::current = us(50);
    ctx.start();
    ctx.poll_one(p, total, std::move(value));
    REQUIRE(value != nullptr);
    REQUIRE(total == 3);
    REQUIRE(ctx.elected() == us(100));

    sim_clock::current = us(110);
    ctx.start();
    ctx.poll_one(p, total, std::move(value));
    REQUIRE(value == nullptr);
    REQUIRE(total == 7);
    REQUIRE(ctx.elected() == us(810));
}

TEST_CASE("scheduler")
{
    test_periodic p;
    test_alarm s;
    test_opportunistic o;

    context<sim_clock> ctx;

    sim_clock::current = us(1);

    // What each pass elected, which a real loop would arm a timer for
    std::vector<time_point> elected;

    // The caller's loop body: caller owns the pollers and feeds them one at a time
    const std::function<void()> pass = [&]()
    {
        ctx.start();
        ctx.poll_one(p);
        ctx.poll_one(s);
        ctx.poll_one(o);
        elected.push_back(ctx.elected());
    };

    SECTION("clock")
    {
        REQUIRE(estd::chrono::time_point<sim_clock, duration>(duration(5)) == us(5));
        REQUIRE(sim_clock::now() == us(1));
    }
    SECTION("time_point")
    {
        // Zero, the epoch, is what asleep reads as
        REQUIRE(time_point() == us(0));
        REQUIRE(none == us(0));
        REQUIRE(us(1000) < us(2000));
        REQUIRE(us(1000) + 500us == us(1500));
        REQUIRE((us(2500) - us(1000)).count() == 1500);
    }
    SECTION("due is a pure query")
    {
        p.start(sim_clock::now());
        s.schedule(us(2500));

        const test_periodic& cp = p;
        const test_alarm& cs = s;
        const test_opportunistic& co = o;

        // Callable on const, and asking repeatedly changes nothing
        REQUIRE_FALSE(cp.due(us(1000)));
        REQUIRE(cp.due(us(1001)));
        REQUIRE(cp.due(us(1001)));
        REQUIRE(p.next() == us(1001));

        REQUIRE_FALSE(cs.due(us(2499)));
        REQUIRE(cs.due(us(2500)));
        REQUIRE(cs.due(us(2500)));
        REQUIRE(s.next() == us(2500));

        REQUIRE(co.due(us(1)));
        REQUIRE(o.last_run() == none);

        // consume is where periodic's schedule moves, last_run is alarm's
        p.consume(us(1001));
        REQUIRE(p.next() == us(2001));
        s.consume(us(2500));
        REQUIRE(s.next() == us(2500));
        s.last_run(us(2500));
        REQUIRE(s.next() == none);
    }
    SECTION("poller_base defaults")
    {
        bare_poller b;

        b.at = us(500);

        // Never consumed, so stays due
        wake(b, us(500));
        wake(b, us(600));
        REQUIRE(b.polls == 2);

        ctx.start();
        ctx.poll_one(b);
        REQUIRE(ctx.elected() == us(500));
    }
    SECTION("accessor only last_run")
    {
        accessor_poller a;

        a.at = us(700);

        wake(a, us(650));
        REQUIRE(a.last_run() == none);

        // The base's no-op mutator runs after poll_one, so the accessor reads
        // what poll_one stamped
        wake(a, us(700));
        REQUIRE(a.last_run() == us(700));
        REQUIRE(a.next() == none);

        // The mutator is reachable, and still a no-op
        a.last_run(us(900));
        REQUIRE(a.last_run() == us(700));
    }
    SECTION("alarm reschedule from poll_one survives")
    {
        s.schedule(us(2500));

        wake(s, us(2500));

        REQUIRE(counts(s.runs) == ints{ 2500 });
        REQUIRE(s.next() == us(3200));
    }
    SECTION("alarm without reschedule sleeps")
    {
        s.schedule(us(2500));

        wake(s, us(2500));
        wake(s, us(3300));
        REQUIRE(s.next() == none);

        // Asleep, so a later wake doesn't run it
        wake(s, us(9000));
        REQUIRE(counts(s.runs) == ints{ 2500, 3300 });
    }
    SECTION("alarm reschedule from due time")
    {
        test_repeat r;

        r.schedule(us(1000));

        // Late wakes, yet each fire is due exactly 500 us after the last
        wake(r, us(1030));
        REQUIRE(r.next() == us(1500));
        wake(r, us(1510));
        REQUIRE(r.next() == us(2000));
        wake(r, us(2001));

        REQUIRE(counts(r.runs) == ints{ 1030, 1510, 2001 });
        REQUIRE(counts(r.next_in_poll) == ints{ 1000, 1500, 2000 });
        REQUIRE(r.next() == none);
    }
    SECTION("alarm fallen far behind clears")
    {
        test_repeat r;

        r.schedule(us(1000));

        // Due again at 1500, already past, so it sleeps rather than catch up
        wake(r, us(2200));
        REQUIRE(counts(r.runs) == ints{ 2200 });
        REQUIRE(r.next() == none);

        wake(r, us(2300));
        REQUIRE(r.runs.size() == 1);
    }
    SECTION("start")
    {
        REQUIRE(ctx.start() == us(1));
        REQUIRE(ctx.elected() == none);

        // Forgets the previous election
        s.schedule(us(2500));
        ctx.poll_one(s);
        REQUIRE(ctx.elected() == us(2500));

        sim_clock::current = us(5);
        REQUIRE(ctx.start() == us(5));
        REQUIRE(ctx.elected() == none);
    }
    SECTION("election")
    {
        ctx.start();

        // All asleep
        ctx.poll_one(p);
        ctx.poll_one(s);
        ctx.poll_one(o);
        REQUIRE(ctx.elected() == none);

        // Smallest wins whatever order they are fed in, opportunistic's zero
        // never does
        s.schedule(us(2500));
        p.start(sim_clock::now());
        REQUIRE(p.next() == us(1001));

        ctx.start();
        ctx.poll_one(s);
        ctx.poll_one(o);
        ctx.poll_one(p);
        REQUIRE(ctx.elected() == us(1001));

        p.stop();
        ctx.start();
        ctx.poll_one(p);
        ctx.poll_one(s);
        REQUIRE(ctx.elected() == us(2500));

        s.cancel();
        ctx.start();
        ctx.poll_one(s);
        REQUIRE(ctx.elected() == none);
    }
    SECTION("elected")
    {
        s.schedule(us(2500));
        p.start(sim_clock::now());

        pass();
        REQUIRE(elected.back() == us(1001));

        // Not fed this pass, so not part of the election
        ctx.start();
        ctx.poll_one(s);
        REQUIRE(ctx.elected() == us(2500));
    }
    SECTION("loop")
    {
        p.start(sim_clock::now());
        s.schedule(us(2500));

        // First pass runs without a sleep, which elects what is scheduled
        pass();

        for(int i = 0; i < 5; ++i)
        {
            sleep_until(elected.back());
            pass();
        }

        SECTION("periodic advance and stop")
        {
            REQUIRE(counts(p.runs) == ints{ 1001, 2001, 3001 });
            REQUIRE(p.next() == none);
        }
        SECTION("alarm self reschedule")
        {
            REQUIRE(counts(s.runs) == ints{ 2500, 3200 });
            // next is still the due time while poll_one runs
            REQUIRE(counts(s.next_in_poll) == ints{ 2500, 3200 });
            REQUIRE(s.next() == none);
        }
        SECTION("opportunistic gap")
        {
            REQUIRE(counts(o.gaps) == ints{ 0, 1000, 1000, 499, 501, 199 });
            REQUIRE(o.last_run() == us(3200));
        }
        SECTION("election sequence")
        {
            REQUIRE(counts(elected) == ints{ 1001, 2001, 2500, 3001, 3200, 0 });
        }
        SECTION("spurious wake")
        {
            // Nothing elected, so only opportunistic runs, measuring the gap
            sim_clock::current += 123us;
            sleep_until(elected.back());
            pass();

            REQUIRE(p.runs.size() == 3);
            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back().count() == 123);
            REQUIRE(elected.back() == none);
        }
        SECTION("cancel")
        {
            s.schedule(sim_clock::now() + 500us);
            s.cancel();

            sim_clock::current += 1000us;
            sleep_until(elected.back());
            pass();

            REQUIRE(s.runs.size() == 2);
            REQUIRE(o.gaps.back().count() == 1000);
            REQUIRE(elected.back() == none);
        }
    }
}

TEST_CASE("scheduler detail::spin_target")
{
    constexpr duration prewake = 200us;
    constexpr time_point armed = time_point(10000us);

    // Usable at compile time
    static_assert(detail::spin_target(armed, time_point(9900us), prewake) == armed,
        "spin_target must be constexpr");

    SECTION("disarmed")
    {
        REQUIRE(detail::spin_target(none, time_point(5000us), prewake) == none);
    }
    SECTION("at or past armed")
    {
        REQUIRE(detail::spin_target(armed, armed, prewake) == none);
        REQUIRE(detail::spin_target(armed, armed + 1us, prewake) == none);
    }
    SECTION("inside the window")
    {
        REQUIRE(detail::spin_target(armed, armed - 1us, prewake) == armed);
        REQUIRE(detail::spin_target(armed, armed - 150us, prewake) == armed);
    }
    SECTION("window edge")
    {
        REQUIRE(detail::spin_target(armed, armed - prewake, prewake) == armed);
        REQUIRE(detail::spin_target(armed, armed - prewake - 1us, prewake) == none);
    }
    SECTION("too far out")
    {
        REQUIRE(detail::spin_target(armed, armed - 5000us, prewake) == none);
    }
    SECTION("zero prewake")
    {
        REQUIRE(detail::spin_target(armed, armed - 1us, duration(0)) == none);
        REQUIRE(detail::spin_target(armed, armed, duration(0)) == none);
    }
}
