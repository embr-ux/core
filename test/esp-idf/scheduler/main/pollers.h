// Test pollers, the loop task that owns them, and the pass/fail and lateness
// bookkeeping the sequence in main.cpp checks against
#pragma once

#include <embr/ux/scheduler.h>
#include <embr/ux/scheduler/idf/context.h>

#include <estd/cstdint.h>

#include <cinttypes>
#include <cstdio>

namespace test {

using namespace embr::ux::scheduler;

// In a namespace, so 'clock' hides ::clock() from <time.h> for everything in
// here rather than clashing with it
using clock = estd::chrono::esp_clock;
using time_point = clock::time_point;
using us = clock::duration;

extern int pass;
extern int fail;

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
// by interrupt plus task wake latency.  With a prewake the loop spins up to the
// time wait() reports, so a poller never runs before it
constexpr int64_t early_us = idf::context::prewake > idf::context::prewake_type::zero() ? 0 : 50;
constexpr int64_t late_us = 300;

// How much lateness may vary across one poller's runs
constexpr int64_t jitter_us = 250;

/// Run count and lateness range
struct rec
{
    volatile int n = 0;
    int64_t lo = INT64_MAX;
    int64_t hi = INT64_MIN;

    void add(time_point sched, time_point now);
    void reset();
};

/// Stops itself after 'count' runs, noting if a scheduled time ever strays
/// from origin plus whole periods
struct ticker : periodic<clock>
{
    const int count;
    rec r;
    time_point origin;
    volatile bool drifted = false;

    ticker(us p, int count) : periodic(p), count(count) {}

    void poll_one(time_point now);
};

/// Runs at 'want', then reschedules itself 'gap' after each run until it has
/// run 'count' times.  next() must still read 'want' in poll_one
struct shot : alarm<clock>
{
    const us gap;
    const int count;
    rec r;
    time_point want;
    volatile int not_due = 0;

    shot(us gap, int count) : gap(gap), count(count) {}

    void poll_one(time_point now);
};

/// Counts every wake.  If 'notified' is nonzero it is when kick() notified,
/// and the wake latency goes into r
struct opp : opportunistic<clock>
{
    rec r;
    volatile int n = 0;
    volatile int gap_bad = 0;
    volatile int64_t notified = 0;
    time_point prev;

    void poll_one(time_point now);
};

extern ticker p1;   ///< 1 ms periodic, 500 runs
extern ticker p10;  ///< 10 ms periodic, 50 runs
extern shot s;      ///< 25 ms apart, 20 runs
extern shot c;      ///< 20 us apart, 200 runs: nearer than a pass takes
extern shot one;    ///< Runs once, reused section to section
extern opp o;

extern idf::context ctx;

/// What the loop's latest pass elected
extern volatile int64_t last_elected;

/// How many wakes wait() reported an armed time to spin out
extern volatile int reported;

/// The caller's side of the contract: owns the pollers, owns the loop
void loop(idf::context& cx);

/// Sleeps at least 'ms', at whatever tick rate
void delay_ms(uint32_t ms);

/// Wakes the loop having stamped when, for opportunistic's latency
void kick();

/// Lateness of each run must sit within bounds, and not wander
void check_late(const char* name, const rec& r);

void run();

}
