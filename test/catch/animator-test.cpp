#include <embr/ux/animator.h>
#include <embr/ux/scheduler.h>

#include <catch2/catch_all.hpp>

#include <vector>

using namespace embr::ux::animator;

namespace {

using embr::ux::scheduler::opportunistic;
using embr::ux::scheduler::context;

// Same simulated clock idea as scheduler-test: static now() reads a settable
// static.  Microseconds, converted to animator::time_point milliseconds
struct sim_clock
{
    using duration = estd::chrono::duration<int64_t, estd::micro>;
    using rep = duration::rep;
    using period = duration::period;
    using time_point = estd::chrono::time_point<sim_clock, duration>;

    static constexpr bool is_steady = true;

    static inline time_point current = time_point(duration(1));

    static time_point now() { return current; }
};

// Scheduler time to animator time, both microseconds since their epoch
time_point to_animator(sim_clock::time_point now)
{
    return time_point(estd::chrono::duration_cast<time_point::duration>(
        now.time_since_epoch()));
}

// Records every eased progress it is handed, and lerps it onto a value
template <class Scalar = float>
struct recorder : animator<Scalar>
{
    std::vector<Scalar> applied;
    Scalar from;
    Scalar to;
    Scalar value;

    recorder(duration length, typename animator<Scalar>::easing_fn easing,
        loop_modes mode = loop_modes::once, Scalar from = Scalar(0), Scalar to = Scalar(1)) :
        animator<Scalar>(length, easing, mode),
        from(from),
        to(to),
        value(from)
    {}

    void apply(Scalar t) override
    {
        applied.push_back(t);
        value = lerp(from, to, t);
    }

    Scalar last() const { return applied.back(); }
};

// Opportunistic poller stepping a list of animators on every wake
struct animator_driver : opportunistic<sim_clock>
{
    std::vector<animator_base*> animators;

    void poll(sim_clock::time_point now)
    {
        for(animator_base* a : animators)
            a->step(to_animator(now));
    }
};

constexpr duration ms(uint16_t count)
{
    return duration(count);
}

time_point at_ms(uint32_t count)
{
    return time_point(time_point::duration(count));
}

bool near(float a, float b)
{
    const float d = a - b;

    return (d < 0 ? -d : d) < 1e-5f;
}

}

TEST_CASE("animator easing")
{
    REQUIRE(easing::linear(0.25f) == 0.25f);

    REQUIRE(easing::in(0.0f) == 0.0f);
    REQUIRE(easing::in(0.5f) == 0.25f);
    REQUIRE(easing::in(1.0f) == 1.0f);

    REQUIRE(easing::out(0.0f) == 0.0f);
    REQUIRE(easing::out(0.5f) == 0.75f);
    REQUIRE(easing::out(1.0f) == 1.0f);

    REQUIRE(easing::in_out(0.0f) == 0.0f);
    REQUIRE(easing::in_out(0.25f) == 0.125f);
    REQUIRE(easing::in_out(0.5f) == 0.5f);
    REQUIRE(easing::in_out(0.75f) == 0.875f);
    REQUIRE(easing::in_out(1.0f) == 1.0f);

    REQUIRE(lerp(10.0f, 20.0f, 0.25f) == 12.5f);
    REQUIRE(lerp(20.0f, 10.0f, 0.5f) == 15.0f);
}

TEST_CASE("animator time_point wraparound")
{
    recorder<> a(ms(1000), &easing::linear<float>, loop_modes::once, 100.0f, 300.0f);

    // Starts 256 ms before the 32-bit millisecond time_point wraps
    a.start(at_ms(UINT32_MAX - 255));

    // 300 ms in, now on the far side of the wrap
    a.step(at_ms(44));
    REQUIRE(near(a.last(), 0.3f));
    REQUIRE(a.running());

    // A 'now' just before start clamps to the beginning
    a.step(at_ms(UINT32_MAX - 300));
    REQUIRE(a.last() == 0.0f);
}

TEST_CASE("animator once")
{
    recorder<> a(ms(1000), &easing::linear<float>, loop_modes::once, 100.0f, 300.0f);

    REQUIRE(!a.running());

    a.step(at_ms(0));
    REQUIRE(a.applied.empty());

    a.start(at_ms(100));
    REQUIRE(a.running());
    REQUIRE(a.applied.size() == 1);
    REQUIRE(a.value == 100.0f);

    a.step(at_ms(350));
    REQUIRE(near(a.last(), 0.25f));
    REQUIRE(a.value == 150.0f);

    a.step(at_ms(600));
    REQUIRE(near(a.last(), 0.5f));
    REQUIRE(a.value == 200.0f);
    REQUIRE(a.running());

    // Lands exactly on the end, then stops
    a.step(at_ms(1500));
    REQUIRE(a.last() == 1.0f);
    REQUIRE(a.value == 300.0f);
    REQUIRE(!a.running());

    // Stopped, so later steps do nothing
    a.step(at_ms(2000));
    REQUIRE(a.applied.size() == 4);
}

TEST_CASE("animator ease in out once")
{
    recorder<> a(ms(1000), &easing::in_out<float>);

    a.start(at_ms(0));
    a.step(at_ms(250));
    REQUIRE(near(a.last(), 0.125f));

    a.step(at_ms(500));
    REQUIRE(near(a.last(), 0.5f));

    a.step(at_ms(750));
    REQUIRE(near(a.last(), 0.875f));

    a.step(at_ms(1000));
    REQUIRE(a.last() == 1.0f);
    REQUIRE(!a.running());
}

TEST_CASE("animator repeat")
{
    recorder<> a(ms(100), &easing::linear<float>, loop_modes::repeat);

    a.start(at_ms(0));
    a.step(at_ms(50));
    REQUIRE(near(a.last(), 0.5f));

    a.step(at_ms(125));
    REQUIRE(near(a.last(), 0.25f));

    a.step(at_ms(390));
    REQUIRE(near(a.last(), 0.9f));
    REQUIRE(a.running());

    a.stop();
    a.step(at_ms(400));
    REQUIRE(a.applied.size() == 4);
}

TEST_CASE("animator ping pong")
{
    recorder<> a(ms(100), &easing::linear<float>, loop_modes::ping_pong);

    a.start(at_ms(0));

    a.step(at_ms(50));
    REQUIRE(near(a.last(), 0.5f));

    a.step(at_ms(100));
    REQUIRE(near(a.last(), 1.0f));

    a.step(at_ms(150));
    REQUIRE(near(a.last(), 0.5f));

    a.step(at_ms(200));
    REQUIRE(near(a.last(), 0.0f));

    a.step(at_ms(225));
    REQUIRE(near(a.last(), 0.25f));
    REQUIRE(a.running());
}

TEST_CASE("animator double scalar")
{
    recorder<double> a(ms(1000), &easing::in<double>);

    a.start(at_ms(0));
    a.step(at_ms(500));
    REQUIRE(a.last() == 0.25);
}

TEST_CASE("animator driven by opportunistic poller")
{
    recorder<> linear(ms(1000), &easing::linear<float>);
    recorder<> eased(ms(1000), &easing::in_out<float>);

    animator_driver driver;
    driver.animators.push_back(&linear);
    driver.animators.push_back(&eased);

    context<sim_clock> ctx;

    sim_clock::current = sim_clock::time_point(sim_clock::duration(1000));

    linear.start(to_animator(sim_clock::current));
    eased.start(to_animator(sim_clock::current));

    // One pass at 250 ms in
    sim_clock::current = sim_clock::time_point(sim_clock::duration(251000));
    ctx.start();
    ctx.poll(driver);

    REQUIRE(near(linear.last(), 0.25f));
    REQUIRE(near(eased.last(), 0.125f));

    // Opportunistic never asks for a wake of its own
    REQUIRE(ctx.elected() == sim_clock::time_point());

    sim_clock::current = sim_clock::time_point(sim_clock::duration(1001000));
    ctx.start();
    ctx.poll(driver);

    REQUIRE(linear.last() == 1.0f);
    REQUIRE(!linear.running());
    REQUIRE(!eased.running());
}
