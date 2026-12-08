// End to end test of embr::ux::scheduler on a real loop task, with real
// esp_timer time and a real gptimer alarm, at the default tick rate.  The
// scheduling logic itself is covered by test/catch/scheduler-test.cpp, and the
// basic gptimer checks by test/esp-idf/catch.
//
// Meant for real hardware: the timing bounds in pollers.h are for real
// silicon.  Under QEMU only build, boot and execution mean anything, timing
// checks are expected to fail there.
//
// Ends with one summary line:
//   SCHEDULER_TEST_RESULT PASS pass=N fail=0
#include "pollers.h"

namespace test {

void run()
{
    printf("== scheduler end to end, prewake %u us ==\n", (unsigned)idf::context::prewake_us);

    // Bootstrap.  The first pass runs without a wake, which only
    // opportunistic answers to, and leaves everything asleep
    CHECK(ctx.init() == ESP_OK, "init");

    // Outside CHECK, whose macro arguments would split at the template comma
    const BaseType_t started = freertos::notifier::start<idf::context, loop>(ctx,
        "scheduler", 4096, configMAX_PRIORITIES - 5);

    CHECK(started == pdPASS, "bootstrap");
    delay_ms(50);

    CHECK(o.n == 1, "first pass, opportunistic ran %d", o.n);
    CHECK(last_elected == 0, "nothing scheduled, elected %" PRId64, last_elected);

    // Two periodics over real time, their runs landing together every 10 ms.
    // Scheduled times are exact: periods add up from start with no drift.
    // Running exactly 'count' times shows stop() from poll_one sticks
    printf("periodic:\n");
    {
        const time_point t0 = clock::now();

        p1.origin = t0;
        p10.origin = t0;
        p1.start(t0);
        p10.start(t0);
        kick();

        for(int i = 0; i < 200 && (p1.r.n < p1.count || p10.r.n < p10.count); ++i) delay_ms(10);
        delay_ms(20);

        CHECK(p1.r.n == p1.count, "1 ms periodic ran %d of %d", p1.r.n, p1.count);
        CHECK(p10.r.n == p10.count, "10 ms periodic ran %d of %d", p10.r.n, p10.count);
        CHECK(!p1.drifted && !p10.drifted, "scheduled times drifted");

        // Lateness doesn't pile up: the bounds hold for the last run too
        check_late("1 ms periodic", p1.r);
        check_late("10 ms periodic", p10.r);

        // wait() reports an armed time to spin out only with a prewake
        if(idf::context::prewake_us > 0) CHECK(reported > 0, "wait never reported a prewake");
        else CHECK(reported == 0, "wait reported %d times with no prewake", reported);
    }

    // One-shot which reschedules itself from poll_one
    printf("one-shot self reschedule:\n");
    {
        s.want = clock::now() + us(5000);
        s.schedule(s.want);
        kick();

        for(int i = 0; i < 200 && s.r.n < s.count; ++i) delay_ms(10);
        delay_ms(30);

        CHECK(s.r.n == s.count, "one-shot ran %d of %d", s.r.n, s.count);
        CHECK(s.not_cleared == 0, "one-shot next not cleared before poll_one");
        check_late("one-shot", s.r);
    }

    // Scheduled far out, then cancelled from this task before it is due
    printf("cancel:\n");
    {
        one.schedule(clock::now() + us(300000));
        kick();
        delay_ms(100);

        one.cancel();
        kick();
        delay_ms(400);

        CHECK(one.r.n == 0, "cancelled one-shot ran %d times", one.r.n);
    }

    // Scheduled from this task, which then wakes the loop to take notice.
    // Near, and half a second out which is long enough for the two counters
    // to drift apart
    printf("cross task schedule:\n");
    {
        const char* names[] = { "3 ms one-shot", "500 ms one-shot" };
        const int64_t outs[] = { 3000, 500000 };

        for(int i = 0; i < 2; ++i)
        {
            one.r.reset();
            one.want = clock::now() + us(outs[i]);
            one.schedule(one.want);
            kick();

            delay_ms(outs[i] / 1000 + 50);

            CHECK(one.r.n == 1, "%s ran %d times", names[i], one.r.n);
            check_late(names[i], one.r);
        }
    }

    // Already past due: runs on the notify alone.  Lateness here is since
    // notify, there being no arm to be late for
    printf("past due:\n");
    {
        one.r.reset();
        one.want = clock::now();
        one.schedule(one.want - us(500));
        ctx.notify();

        delay_ms(50);

        CHECK(one.r.n == 1, "past due one-shot ran %d times", one.r.n);
        check_late("past due", one.r);
    }

    // Wakes with something armed but far off: only opportunistic answers,
    // promptly, once each.  A wake this far from the armed time must not
    // spin towards it, which the latency shows.  Then the armed one-shot
    // still fires, and with nothing armed after, nothing wakes at all
    printf("notify wakes, then idle:\n");
    {
        const int before = o.n;
        const int spun = reported;

        one.r.reset();
        o.r.reset();
        one.want = clock::now() + us(250000);
        one.schedule(one.want);

        for(int i = 0; i < 5; ++i)
        {
            kick();
            delay_ms(20);
        }

        CHECK(o.n - before == 5, "opportunistic ran %d of 5 wakes", o.n - before);
        CHECK(one.r.n == 0, "timed poller ran on a bare notify");
        CHECK(o.gap_bad == 0, "opportunistic last_run mismatches %d", o.gap_bad);
        check_late("notify wake", o.r);
        CHECK(reported == spun, "far off notify reported a target %d times", reported - spun);

        delay_ms(250);

        CHECK(one.r.n == 1, "armed one-shot ran %d times", one.r.n);
        check_late("armed behind notifies", one.r);

        const int after = o.n;

        delay_ms(200);

        CHECK(o.n == after, "woke %d times with nothing armed", o.n - after);
        CHECK(last_elected == 0, "idle, elected %" PRId64, last_elected);
    }

    // Reschedules itself 20 us out, nearer than a pass takes, so arming keeps
    // landing on the edge of past due.  It must never stall
    printf("near-now chain:\n");
    {
        c.want = clock::now() + us(20);
        c.schedule(c.want);
        kick();

        for(int i = 0; i < 200 && c.r.n < c.count; ++i) delay_ms(10);

        CHECK(c.r.n == c.count, "chain ran %d of %d", c.r.n, c.count);
    }

    printf("SCHEDULER_TEST_RESULT %s pass=%d fail=%d\n", fail ? "FAIL" : "PASS", pass, fail);
}

}

extern "C" void app_main()
{
    test::run();
}
