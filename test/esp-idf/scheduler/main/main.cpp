// End to end test of embr::ux::scheduler on a real loop task, with real
// esp_timer time and a real gptimer alarm.  The scheduling logic itself is
// covered by test/catch/scheduler-test.cpp, and the basic gptimer checks by
// test/esp-idf/catch.
//
// Meant for real hardware: the timing bounds below are for real silicon.
// Under QEMU only build, boot and execution mean anything, timing checks
// are expected to fail there.
//
// Ends with one summary line:
//   SCHEDULER_TEST_RESULT PASS pass=N fail=0
#include <embr/ux/scheduler.h>
#include <embr/ux/scheduler/idf.h>

#include <algorithm>
#include <cinttypes>
#include <cstdint>
#include <cstdio>

using namespace embr::ux::scheduler;

namespace {

// Inside the anonymous namespace, so 'clock' hides ::clock() from <time.h>
// for everything in here.  That's why the test body is run() in here too,
// rather than in app_main at global scope where the two would clash
using clock = estd::chrono::esp_clock;
using time_point = clock::time_point;
using us = clock::duration;

int pass = 0;
int fail = 0;

#define CHECK(cond, ...) \
    do \
    { \
        if(cond) ++pass; \
        else \
        { \
            ++fail; \
            printf("FAIL %s:%d: %s  ", __FILE__, __LINE__, #cond); \
            printf(__VA_ARGS__); \
            printf("\n"); \
        } \
    } while(0)

// Timing bounds, microseconds.  Lateness is when a poller actually ran minus
// when it was scheduled for.  An alarm may be a little early, since the
// gptimer and esp_timer are different counters lined up at each arm, and late
// by interrupt plus task wake latency
// TODO: Chosen from the datasheet-ish expectation, not yet measured: tune
// after the first run on hardware
constexpr std::int64_t early_us = 50;
constexpr std::int64_t late_us = 300;

// How much lateness may vary across one poller's runs
constexpr std::int64_t jitter_us = 250;

std::int64_t T(time_point t) { return t.time_since_epoch().count(); }

template <int Cap>
struct rec
{
    std::int64_t sched[Cap];
    std::int64_t actual[Cap];
    volatile int n = 0;

    void add(time_point s, time_point t)
    {
        if(n >= Cap) return;

        sched[n] = T(s);
        actual[n] = T(t);
        n = n + 1;
    }

    void reset() { n = 0; }

    std::int64_t min_late() const
    {
        std::int64_t m = INT64_MAX;
        for(int i = 0; i < n; ++i) m = std::min(m, actual[i] - sched[i]);
        return m;
    }

    std::int64_t max_late() const
    {
        std::int64_t m = INT64_MIN;
        for(int i = 0; i < n; ++i) m = std::max(m, actual[i] - sched[i]);
        return m;
    }
};

constexpr int n1 = 500;     // 1 ms periodic, 500 ms
constexpr int n10 = 50;     // 10 ms periodic, 500 ms
constexpr int nshot = 20;   // self rescheduling one-shot, 25 ms apart
constexpr int nchain = 200; // self rescheduling one-shot, near-now

rec<n1> r1;
rec<n10> r10;
rec<nshot> rshot;
rec<1> rlong, rcross, rpast;
rec<8> ropp;

// Pollers: each records into its rec, from poll
struct periodic1 : periodic<clock>
{
    periodic1() : periodic(us(1000)) {}

    void poll(time_point now)
    {
        r1.add(next() - period(), now);
        if(r1.n >= n1) stop();
    }
};

struct periodic10 : periodic<clock>
{
    periodic10() : periodic(us(10000)) {}

    void poll(time_point now)
    {
        r10.add(next() - period(), now);
        if(r10.n >= n10) stop();
    }
};

// Reschedules itself 25 ms out.  next() must already be zero in poll
struct shot : one_shot<clock>
{
    time_point want;
    volatile int next_set_in_poll = 0;

    void poll(time_point now)
    {
        if(next() != time_point()) next_set_in_poll = next_set_in_poll + 1;

        rshot.add(want, now);

        if(rshot.n < nshot)
        {
            want = now + us(25000);
            schedule(want);
        }
    }
};

// Reschedules itself a few microseconds out, which is nearer than a pass
// takes: arming is right on the edge of past due every time
struct chain : one_shot<clock>
{
    volatile int n = 0;

    void poll(time_point now)
    {
        n = n + 1;
        if(n < nchain) schedule(now + us(20));
    }
};

struct once : one_shot<clock>
{
    rec<1>* r = nullptr;
    time_point want;

    void poll(time_point now) { r->add(want, now); }
};

// Counts every wake.  If 'notified' is nonzero it is when notify was called,
// and the wake latency goes into ropp
struct opp : opportunistic<clock>
{
    volatile int n = 0;
    volatile int gap_bad = 0;
    volatile std::int64_t notified = 0;
    time_point prev;

    void poll(time_point now)
    {
        // last_run is the previous run: it must be what we saw last time
        if(n > 0 && last_run() != prev) gap_bad = gap_bad + 1;

        const std::int64_t at = notified;

        if(at != 0)
        {
            notified = 0;
            ropp.add(time_point(us(at)), now);
        }

        prev = now;
        n = n + 1;
    }
};

periodic1 p1;
periodic10 p10;
shot s;
chain c;
once cancelled;
once cross;
once past;
once longer;
opp o;

idf::context ctx;

volatile std::int64_t last_elected = -1;

// The caller's side of the contract: owns the pollers, owns the loop
void loop(void*)
{
    for(;;)
    {
        ctx.start();
        ctx.poll(p1);
        ctx.poll(p10);
        ctx.poll(s);
        ctx.poll(c);
        ctx.poll(cancelled);
        ctx.poll(cross);
        ctx.poll(past);
        ctx.poll(longer);
        ctx.poll(o);

        const time_point elected = ctx.elected();

        last_elected = T(elected);
        ctx.arm(elected);
        ctx.wait();
    }
}

void delay_ms(std::uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }

// Wake the loop having stamped when, for opportunistic's latency
void kick()
{
    o.notified = T(clock::now());
    ctx.notify();
}

// Lateness of each run must sit within bounds, and not wander
template <int Cap>
void check_late(const char* name, const rec<Cap>& r)
{
    printf("  %s: n=%d lateness %" PRId64 "..%" PRId64 " us\n",
        name, r.n, r.n > 0 ? r.min_late() : 0, r.n > 0 ? r.max_late() : 0);

    CHECK(r.n > 0, "%s ran", name);
    if(r.n == 0) return;

    CHECK(r.min_late() >= -early_us, "%s early by %" PRId64, name, -r.min_late());
    CHECK(r.max_late() <= late_us, "%s late by %" PRId64, name, r.max_late());
    CHECK(r.max_late() - r.min_late() <= jitter_us, "%s jitter %" PRId64,
        name, r.max_late() - r.min_late());
}

void run()
{
    printf("== scheduler end to end ==\n");

    // Bootstrap
    CHECK(ctx.init() == ESP_OK, "init");
    CHECK(ctx.notifier().start(loop, nullptr, "scheduler", 4096, configMAX_PRIORITIES - 5) == pdPASS,
        "bootstrap");
    delay_ms(50);

    // The first pass runs without a wake, which only opportunistic answers to,
    // and leaves everything asleep
    CHECK(o.n == 1, "first pass, opportunistic ran %d", o.n);
    CHECK(last_elected == 0, "nothing scheduled, elected %" PRId64, last_elected);

    // Two periodics over real time, their runs landing together every 10 ms.
    // Scheduled times are exact: periods add up from start with no drift
    printf("periodic:\n");
    {
        const time_point t0 = clock::now();

        p1.start(t0);
        p10.start(t0);
        kick();

        for(int i = 0; i < 200 && (r1.n < n1 || r10.n < n10); ++i) delay_ms(10);
        delay_ms(20);

        CHECK(r1.n == n1, "1 ms periodic ran %d of %d", r1.n, n1);
        CHECK(r10.n == n10, "10 ms periodic ran %d of %d", r10.n, n10);
        CHECK(p1.next() == time_point(), "1 ms periodic stop() from poll sticks");
        CHECK(p10.next() == time_point(), "10 ms periodic stop() from poll sticks");

        bool exact = true;
        for(int i = 0; i < r1.n; ++i) exact = exact && r1.sched[i] == T(t0) + 1000 * (i + 1);
        for(int i = 0; i < r10.n; ++i) exact = exact && r10.sched[i] == T(t0) + 10000 * (i + 1);
        CHECK(exact, "scheduled times drifted");

        // Lateness doesn't pile up: the bounds below hold for the last run too
        check_late("1 ms periodic", r1);
        check_late("10 ms periodic", r10);

        CHECK(last_elected == 0, "periodics done, elected %" PRId64, last_elected);
    }

    // One-shot which reschedules itself from poll, 25 ms apart
    printf("one-shot self reschedule:\n");
    {
        s.want = clock::now() + us(5000);
        s.schedule(s.want);
        kick();

        for(int i = 0; i < 200 && rshot.n < nshot; ++i) delay_ms(10);
        delay_ms(20);

        CHECK(rshot.n == nshot, "one-shot ran %d of %d", rshot.n, nshot);
        CHECK(s.next_set_in_poll == 0, "one-shot next not cleared before poll");
        CHECK(s.next() == time_point(), "one-shot ended asleep");
        check_late("one-shot", rshot);
    }

    // Scheduled far out, then cancelled from this task before it is due
    printf("cancel:\n");
    {
        cancelled.r = &rlong;
        cancelled.schedule(clock::now() + us(300000));
        kick();

        delay_ms(100);

        cancelled.cancel();
        kick();

        delay_ms(400);

        CHECK(rlong.n == 0, "cancelled one-shot ran %d times", rlong.n);
        CHECK(last_elected == 0, "cancelled, elected %" PRId64, last_elected);
    }

    // Scheduled from this task, which then wakes the loop to take notice
    printf("cross task schedule:\n");
    {
        cross.r = &rcross;
        cross.want = clock::now() + us(3000);
        cross.schedule(cross.want);
        kick();

        delay_ms(50);

        CHECK(rcross.n == 1, "cross task one-shot ran %d times", rcross.n);
        check_late("cross task one-shot", rcross);
    }

    // Already past due: runs on the notify alone.  Lateness here is since
    // notify, there being no arm to be late for
    printf("past due:\n");
    {
        past.r = &rpast;
        past.schedule(clock::now() - us(500));
        o.notified = 0;

        // Stamp by hand so the one-shot's 'sched' is the moment of notify
        past.want = clock::now();
        ctx.notify();

        delay_ms(50);

        CHECK(rpast.n == 1, "past due one-shot ran %d times", rpast.n);
        if(rpast.n == 1)
        {
            printf("  past due: wake %" PRId64 " us\n", rpast.actual[0] - rpast.sched[0]);
            CHECK(rpast.actual[0] - rpast.sched[0] <= late_us, "past due wake %" PRId64,
                rpast.actual[0] - rpast.sched[0]);
        }
    }

    // Half a second out, which is long enough for the two counters to drift
    printf("long arm:\n");
    {
        longer.r = &rlong;
        rlong.reset();
        longer.want = clock::now() + us(500000);
        longer.schedule(longer.want);
        kick();

        delay_ms(700);

        CHECK(rlong.n == 1, "long one-shot ran %d times", rlong.n);
        check_late("long one-shot", rlong);
    }

    // Wakes with nothing due: only opportunistic answers, promptly, once each
    printf("notify wakes:\n");
    {
        const int before = o.n;
        const int polled1 = r1.n;
        const int polledshot = rshot.n;

        ropp.reset();

        for(int i = 0; i < 5; ++i)
        {
            kick();
            delay_ms(20);
        }

        CHECK(o.n - before == 5, "opportunistic ran %d of 5 wakes", o.n - before);
        CHECK(r1.n == polled1 && rshot.n == polledshot, "timed poller ran on a bare notify");
        CHECK(o.gap_bad == 0, "opportunistic last_run mismatches %d", o.gap_bad);
        check_late("notify wake", ropp);
    }

    // Nothing armed, nothing wakes: the alarm really is disarmed
    printf("idle:\n");
    {
        const int before = o.n;

        delay_ms(200);

        CHECK(o.n == before, "woke %d times with nothing armed", o.n - before);
        CHECK(last_elected == 0, "idle, elected %" PRId64, last_elected);
    }

    // A one-shot which reschedules itself 20 us out, nearer than a pass takes,
    // so arming keeps landing on the edge of past due.  It must never stall
    printf("near-now chain:\n");
    {
        c.schedule(clock::now() + us(20));
        kick();

        for(int i = 0; i < 200 && c.n < nchain; ++i) delay_ms(10);

        CHECK(c.n == nchain, "chain ran %d of %d", c.n, nchain);
    }

    printf("SCHEDULER_TEST_RESULT %s pass=%d fail=%d\n", fail ? "FAIL" : "PASS", pass, fail);
}

}

extern "C" void app_main()
{
    run();
}
