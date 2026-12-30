#include "pollers.h"

#include <embr/ux/scheduler/idf/context.hpp>

#include <algorithm>

namespace test {

int pass = 0;
int fail = 0;

static int64_t T(time_point t) { return t.time_since_epoch().count(); }

void rec::add(time_point sched, time_point now)
{
    const int64_t late = T(now) - T(sched);

    lo = std::min(lo, late);
    hi = std::max(hi, late);
    n = n + 1;
}

void rec::reset()
{
    n = 0;
    lo = INT64_MAX;
    hi = INT64_MIN;
}

void ticker::poll_one(time_point now)
{
    // consume already moved next on by a period
    const time_point sched = next() - period();

    if(sched != origin + us(period().count() * (r.n + 1))) drifted = true;

    r.add(sched, now);
    if(r.n >= count) stop();
}

void shot::poll_one(time_point now)
{
    if(next() != want) not_due = not_due + 1;

    r.add(want, now);

    if(r.n < count)
    {
        want = now + gap;
        schedule(want);
    }
}

void opp::poll_one(time_point now)
{
    // last_run is the previous run: it must be what we saw last time
    if(n > 0 && last_run() != prev) gap_bad = gap_bad + 1;

    const int64_t at = notified;

    if(at != 0)
    {
        notified = 0;
        r.add(time_point(us(at)), now);
    }

    prev = now;
    n = n + 1;
}

ticker p1(us(1000), 500);
ticker p10(us(10000), 50);
shot s(us(25000), 20);
shot c(us(20), 200);
shot one(us(0), 1);
opp o;

idf::context ctx;

volatile int64_t last_elected = -1;
volatile int reported = 0;

void loop(void* arg)
{
    auto& cx = *(idf::context*) arg;

    cx.attach();

    for(;;)
    {
        cx.start();
        cx.poll_one(p1);
        cx.poll_one(p10);
        cx.poll_one(s);
        cx.poll_one(c);
        cx.poll_one(one);
        cx.poll_one(o);

        const time_point elected = cx.elected();

        last_elected = T(elected);
        cx.arm(elected);

        const bool due = cx.due();

        // Sleeps until its alarm, or with nothing scheduled until the test
        // task's kick().  Spinning out a prewake is up to us
        const time_point spin = cx.wait_any();

        // due = true means no innate wait occurs, so no notified
        CHECK(cx.notified() == idf::context::bit || due,
            "Unexpected notification value=%" PRIx32, cx.notified());

        if(spin != cx.none)
        {
            reported = reported + 1;
            while(clock::now() < spin) {}
        }
    }
}

// vTaskDelay(n) can return after only n - 1 full ticks, and at the default
// 100 Hz pdMS_TO_TICKS rounds down to whole 10 ms ticks, so add a tick rather
// than come up short.  Only sequences the test's steps: the scheduler itself
// never waits on a tick
void delay_ms(uint32_t ms) { vTaskDelay(pdMS_TO_TICKS(ms) + 1); }

void kick()
{
    o.notified = T(clock::now());
    ctx.notify();
}

void check_late(const char* name, const rec& r)
{
    printf("  %s: n=%d lateness %" PRId64 "..%" PRId64 " us\n",
        name, r.n, r.n > 0 ? r.lo : 0, r.n > 0 ? r.hi : 0);

    CHECK(r.n > 0, "%s ran", name);
    if(r.n == 0) return;

    CHECK(r.lo >= -early_us, "%s early by %" PRId64, name, -r.lo);
    CHECK(r.hi <= late_us, "%s late by %" PRId64, name, r.hi);
    CHECK(r.hi - r.lo <= jitter_us, "%s jitter %" PRId64, name, r.hi - r.lo);
}

}
