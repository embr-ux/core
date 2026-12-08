#include <embr/ux/animator.h>
#include <embr/ux/scheduler.h>

#include <catch2/catch_all.hpp>

using namespace embr::ux::animator;
using namespace estd::chrono_literals;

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

// Plain millisecond clock for driving animators directly.  Its epoch is
// whatever at_ms() says, 64 bits wide so tests can go past where the
// animator's 32-bit milliseconds wrap
struct test_clock
{
    using rep = int64_t;
    using period = estd::milli;
    using duration = estd::chrono::duration<rep, period>;
    using time_point = estd::chrono::time_point<test_clock, duration>;
};

using test_time = test_clock::time_point;

template <class Scalar = float>
using test_linear = linear<test_time, Scalar>;

template <class Scalar = float>
using test_in = in<test_time, Scalar>;

template <class Scalar = float>
using test_out = out<test_time, Scalar>;

template <class Scalar = float>
using test_in_out = in_out<test_time, Scalar>;

sim_clock::time_point sim_ms(int64_t count)
{
    return sim_clock::time_point(sim_clock::duration(count * 1000));
}

test_time at_ms(int64_t count)
{
    return test_time(test_clock::duration(count));
}

// Where the animator's 32-bit milliseconds wrap
constexpr int64_t wrap_ms = int64_t(1) << 32;

bool near(float a, float b)
{
    const float d = a - b;

    return (d < 0 ? -d : d) < 1e-5f;
}

// A custom curve with state of its own: snaps progress to a number of steps
// and counts how often it is asked
class stepped : public animator<test_time, float>
{
    const int steps_;

public:
    mutable int calls_ = 0;

    stepped(duration length, int steps) :
        animator<test_time, float>(length),
        steps_(steps)
    {}

    float ease(float t) const override
    {
        ++calls_;
        return float(int(t * float(steps_))) / float(steps_);
    }
};

// A periodic poller which owns its animators and polls them itself,
// lerping each onto a position
struct slider : periodic<sim_clock>
{
    linear<sim_clock::time_point, float> straight_{1000ms};
    in_out<sim_clock::time_point, float> eased_{1000ms};

    float straight_x_ = 0;
    float eased_x_ = 0;

    slider() : periodic(sim_clock::duration(250000)) {}

    void poll_one(sim_clock::time_point now)
    {
        // The scheduler's own microsecond time goes straight in
        straight_x_ = lerp(10.0f, 110.0f, straight_.poll_one(now));
        eased_x_ = lerp(10.0f, 110.0f, eased_.poll_one(now));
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
    const test_linear<> l(100ms);
    const test_in<> i(100ms);
    const test_out<> o(100ms);
    const test_in_out<> io(100ms);

    REQUIRE(l.ease(0.25f) == easing::linear(0.25f));
    REQUIRE(i.ease(0.5f) == easing::in(0.5f));
    REQUIRE(o.ease(0.5f) == easing::out(0.5f));
    REQUIRE(io.ease(0.25f) == easing::in_out(0.25f));

    // Through the base, as a caller holding any animator<float> would
    const animator<test_time, float>& a = io;
    REQUIRE(a.ease(0.75f) == 0.875f);
}

TEST_CASE("animator time_point wraparound")
{
    test_linear<> a(1000ms);

    // The caller's 64-bit time starts 256 ms before the animator's 32-bit
    // milliseconds wrap
    a.start(at_ms(wrap_ms - 256));

    // 300 ms in, past the wrap once narrowed
    REQUIRE(near(a.poll_one(at_ms(wrap_ms + 44)), 0.3f));
    REQUIRE(a.running());

    // A 'now' just before start clamps to the beginning
    REQUIRE(a.poll_one(at_ms(wrap_ms - 300)) == 0.0f);

    // Many wraps further along, only the narrowed difference matters
    a.start(at_ms(wrap_ms * 5 - 100));
    REQUIRE(near(a.poll_one(at_ms(wrap_ms * 5 + 150)), 0.25f));
}

TEST_CASE("animator once")
{
    test_linear<> a(1000ms);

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
    test_in_out<> a(1000ms);

    a.start(at_ms(0));
    REQUIRE(near(a.poll_one(at_ms(250)), 0.125f));
    REQUIRE(near(a.poll_one(at_ms(500)), 0.5f));
    REQUIRE(near(a.poll_one(at_ms(750)), 0.875f));
    REQUIRE(a.poll_one(at_ms(1000)) == 1.0f);
    REQUIRE(!a.running());
}

TEST_CASE("animator repeat")
{
    test_linear<> a(100ms, loop_modes::repeat);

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
    test_linear<> a(100ms, loop_modes::ping_pong);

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
    test_in<double> a(1000ms);

    a.start(at_ms(0));
    REQUIRE(a.poll_one(at_ms(500)) == 0.25);
}

TEST_CASE("animator custom ease with state")
{
    stepped a(1000ms, 4);

    a.start(at_ms(0));

    REQUIRE(a.poll_one(at_ms(200)) == 0.0f);
    REQUIRE(a.poll_one(at_ms(300)) == 0.25f);
    REQUIRE(a.poll_one(at_ms(740)) == 0.5f);
    REQUIRE(a.poll_one(at_ms(760)) == 0.75f);
    REQUIRE(a.poll_one(at_ms(1000)) == 1.0f);
    REQUIRE(a.calls_ == 5);
}

TEST_CASE("animator polled by its owning poller")
{
    slider s;
    context<sim_clock> ctx;

    sim_clock::current = sim_ms(1);

    s.straight_.start(sim_clock::current);
    s.eased_.start(sim_clock::current);
    s.start(sim_clock::current);

    // First poll lands 250 ms in
    sim_clock::current = sim_ms(251);
    ctx.start();
    ctx.poll_one(s);

    REQUIRE(near(s.straight_x_, 35.0f));
    REQUIRE(near(s.eased_x_, 22.5f));
    REQUIRE(ctx.elected() == sim_ms(501));

    // Then 1000 ms in, both land on the end and stop
    sim_clock::current = sim_ms(1001);
    ctx.start();
    ctx.poll_one(s);

    REQUIRE(s.straight_x_ == 110.0f);
    REQUIRE(s.eased_x_ == 110.0f);
    REQUIRE(!s.straight_.running());
    REQUIRE(!s.eased_.running());
}
