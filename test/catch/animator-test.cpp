#include <embr/ux/animator.h>
#include <embr/ux/scheduler.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux::animator;

namespace {

using embr::ux::scheduler::periodic;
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

// Scheduler microseconds to animator milliseconds
time_point to_animator(sim_clock::time_point now)
{
    return time_point(estd::chrono::duration_cast<time_point::duration>(
        now.time_since_epoch()));
}

sim_clock::time_point sim_ms(int64_t count)
{
    return sim_clock::time_point(sim_clock::duration(count * 1000));
}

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

// A custom curve with state of its own: snaps progress to a number of steps
// and counts how often it is asked
class stepped : public animator<float>
{
    const int steps_;

public:
    mutable int calls = 0;

    stepped(duration length, int steps) :
        animator<float>(length),
        steps_(steps)
    {}

    float ease(float t) const override
    {
        ++calls;
        return float(int(t * float(steps_))) / float(steps_);
    }
};

// A periodic poller which owns its animators and polls them itself,
// lerping each onto a position
struct slider : periodic<sim_clock>
{
    linear<float> straight{ms(1000)};
    in_out<float> eased{ms(1000)};

    float straight_x = 0;
    float eased_x = 0;

    slider() : periodic(sim_clock::duration(250000)) {}

    void poll_one(sim_clock::time_point now)
    {
        const embr::ux::animator::time_point at = to_animator(now);

        straight_x = lerp(10.0f, 110.0f, straight.poll_one(at));
        eased_x = lerp(10.0f, 110.0f, eased.poll_one(at));
    }
};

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

TEST_CASE("animator curves forward to easing")
{
    const linear<float> l(ms(100));
    const in<float> i(ms(100));
    const out<float> o(ms(100));
    const in_out<float> io(ms(100));

    REQUIRE(l.ease(0.25f) == easing::linear(0.25f));
    REQUIRE(i.ease(0.5f) == easing::in(0.5f));
    REQUIRE(o.ease(0.5f) == easing::out(0.5f));
    REQUIRE(io.ease(0.25f) == easing::in_out(0.25f));

    // Through the base, as a caller holding any animator<float> would
    const animator<float>& a = io;
    REQUIRE(a.ease(0.75f) == 0.875f);
}

TEST_CASE("animator time_point wraparound")
{
    linear<float> a(ms(1000));

    // Starts 256 ms before the 32-bit millisecond time_point wraps
    a.start(at_ms(UINT32_MAX - 255));

    // 300 ms in, now on the far side of the wrap
    REQUIRE(near(a.poll_one(at_ms(44)), 0.3f));
    REQUIRE(a.running());

    // A 'now' just before start clamps to the beginning
    REQUIRE(a.poll_one(at_ms(UINT32_MAX - 300)) == 0.0f);
}

TEST_CASE("animator once")
{
    linear<float> a(ms(1000));

    // Never started: holds at the start value
    REQUIRE(!a.running());
    REQUIRE(a.poll_one(at_ms(500)) == 0.0f);

    a.start(at_ms(100));
    REQUIRE(a.running());

    REQUIRE(a.poll_one(at_ms(100)) == 0.0f);
    REQUIRE(near(a.poll_one(at_ms(350)), 0.25f));
    REQUIRE(near(a.poll_one(at_ms(600)), 0.5f));
    REQUIRE(a.running());

    // Lands exactly on the end, then stops
    REQUIRE(a.poll_one(at_ms(1500)) == 1.0f);
    REQUIRE(!a.running());

    // Finished: holds at the end value, whatever the time
    REQUIRE(a.poll_one(at_ms(2000)) == 1.0f);
    REQUIRE(a.poll_one(at_ms(0)) == 1.0f);

    // Restarting runs it again
    a.start(at_ms(3000));
    REQUIRE(near(a.poll_one(at_ms(3500)), 0.5f));
}

TEST_CASE("animator ease in out once")
{
    in_out<float> a(ms(1000));

    a.start(at_ms(0));
    REQUIRE(near(a.poll_one(at_ms(250)), 0.125f));
    REQUIRE(near(a.poll_one(at_ms(500)), 0.5f));
    REQUIRE(near(a.poll_one(at_ms(750)), 0.875f));
    REQUIRE(a.poll_one(at_ms(1000)) == 1.0f);
    REQUIRE(!a.running());
}

TEST_CASE("animator repeat")
{
    linear<float> a(ms(100), loop_modes::repeat);

    a.start(at_ms(0));
    REQUIRE(near(a.poll_one(at_ms(50)), 0.5f));
    REQUIRE(near(a.poll_one(at_ms(125)), 0.25f));
    REQUIRE(near(a.poll_one(at_ms(390)), 0.9f));
    REQUIRE(a.running());

    // Stopped: back to the start value
    a.stop();
    REQUIRE(!a.running());
    REQUIRE(a.poll_one(at_ms(450)) == 0.0f);
}

TEST_CASE("animator ping pong")
{
    linear<float> a(ms(100), loop_modes::ping_pong);

    a.start(at_ms(0));

    REQUIRE(near(a.poll_one(at_ms(50)), 0.5f));
    REQUIRE(near(a.poll_one(at_ms(100)), 1.0f));
    REQUIRE(near(a.poll_one(at_ms(150)), 0.5f));
    REQUIRE(near(a.poll_one(at_ms(200)), 0.0f));
    REQUIRE(near(a.poll_one(at_ms(225)), 0.25f));
    REQUIRE(a.running());
}

TEST_CASE("animator double scalar")
{
    in<double> a(ms(1000));

    a.start(at_ms(0));
    REQUIRE(a.poll_one(at_ms(500)) == 0.25);
}

TEST_CASE("animator custom ease with state")
{
    stepped a(ms(1000), 4);

    a.start(at_ms(0));

    REQUIRE(a.poll_one(at_ms(200)) == 0.0f);
    REQUIRE(a.poll_one(at_ms(300)) == 0.25f);
    REQUIRE(a.poll_one(at_ms(740)) == 0.5f);
    REQUIRE(a.poll_one(at_ms(760)) == 0.75f);
    REQUIRE(a.poll_one(at_ms(1000)) == 1.0f);
    REQUIRE(a.calls == 5);
}

TEST_CASE("animator polled by its owning poller")
{
    slider s;
    context<sim_clock> ctx;

    sim_clock::current = sim_ms(1);

    s.straight.start(to_animator(sim_clock::current));
    s.eased.start(to_animator(sim_clock::current));
    s.start(sim_clock::current);

    // First poll lands 250 ms in
    sim_clock::current = sim_ms(251);
    ctx.start();
    ctx.poll_one(s);

    REQUIRE(near(s.straight_x, 35.0f));
    REQUIRE(near(s.eased_x, 22.5f));
    REQUIRE(ctx.elected() == sim_ms(501));

    // Then 1000 ms in, both land on the end and stop
    sim_clock::current = sim_ms(1001);
    ctx.start();
    ctx.poll_one(s);

    REQUIRE(s.straight_x == 110.0f);
    REQUIRE(s.eased_x == 110.0f);
    REQUIRE(!s.straight.running());
    REQUIRE(!s.eased.running());
}
