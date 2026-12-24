#include <embr/ux/scheduler/idf/context.hpp>

#include <esp_timer.h>

#include <catch2/catch_all.hpp>

// Only the esp-idf side of scheduler::idf::context.  The scheduling logic is
// covered by test/catch/scheduler-test.cpp.
//
// A gptimer can't be released once init() has made it, so this is one test
// case with each step following the last, rather than sections which would
// re-enter and init again.
//
// The test task itself plays the loop task: it attaches, and notifications
// are counted with a timed ulTaskNotifyTake instead of wait() so a missed
// alarm fails the test rather than hanging it.  Where wait() itself is under
// test, a backstop timer notifies after a while so a wait() which wrongly
// sleeps fails on time instead.  Timing checks are one sided and loose,
// since QEMU timing is finicky.

namespace {

using context = embr::ux::scheduler::idf::context;

// Wait this long for an alarm which ought to fire
constexpr TickType_t fire_timeout = pdMS_TO_TICKS(2000);

// wait() returning within this long counts as right away
constexpr int64_t prompt_us = 50000;

// Notifies once, 'after_us' after construction (2 s by default), for as
// long as it lives
struct backstop
{
    esp_timer_handle_t timer_ = nullptr;

    explicit backstop(context& ctx, uint64_t after_us = 2000000)
    {
        esp_timer_create_args_t args{};

        args.callback = [](void* arg) { static_cast<context*>(arg)->notify(); };
        args.arg = &ctx;
        args.name = "backstop";

        ESP_ERROR_CHECK(esp_timer_create(&args, &timer_));
        ESP_ERROR_CHECK(esp_timer_start_once(timer_, after_us));
    }

    ~backstop()
    {
        // Fails harmlessly once it has already fired
        esp_timer_stop(timer_);
        ESP_ERROR_CHECK(esp_timer_delete(timer_));
    }
};

// What wait() returned, and how long it took in microseconds
struct waited
{
    context::time_point t;
    int64_t took;
};

// wait(), or another of its kind such as wait_any(), under a backstop
template <class Wait>
waited timed_wait(context& ctx, Wait w, uint64_t backstop_us = 2000000)
{
    const backstop b(ctx, backstop_us);
    const int64_t start = esp_timer_get_time();
    const context::time_point t = w(ctx);

    return waited{t, esp_timer_get_time() - start};
}

waited timed_wait(context& ctx, uint64_t backstop_us = 2000000)
{
    return timed_wait(ctx, [](context& c) { return c.wait(); }, backstop_us);
}

}

TEST_CASE("scheduler idf context")
{
    // Block scope, so 'clock' hides ::clock() from <time.h> rather than
    // clashing with it
    using clock = estd::chrono::esp_clock;
    using us = clock::duration;

    context ctx;

    REQUIRE(ctx.init() == ESP_OK);

    ctx.attach();

    // Alarm fires a future target, and not grossly early.  Target is 100 ms
    // out, probing at 20 ms must see nothing yet
    {
        const clock::time_point target = clock::now() + us(100000);

        ctx.arm(target);

        REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20)) == 0);
        REQUIRE(ulTaskNotifyTake(pdTRUE, fire_timeout) > 0);

        // Allow 1 ms of slack against the target
        REQUIRE(clock::now() >= target - us(1000));
    }

    // A target already passed arms nothing and notifies nothing, since
    // alarm counts which have passed never fire.  wait() returns right away,
    // with nothing to spin since the target itself is past
    {
        ctx.arm(clock::now() - us(1000));

        REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20)) == 0);

        const waited w = timed_wait(ctx);

        REQUIRE(w.took < prompt_us);
        REQUIRE(w.t == context::none);
    }

    // With a prewake, a target inside the window but not yet reached is due
    // too: wait() returns right away, without a notify, and reports the
    // target to spin out.  Only built with a nonzero prewake.  20 us short
    // of the window's edge leaves room for the arm to land.  The backstop
    // goes up first, since under QEMU making it can outlast the target
    if constexpr(context::prewake > us(20))
    {
        const backstop b(ctx);
        const clock::time_point target = clock::now() + (context::prewake - us(20));

        ctx.arm(target);

        const context::time_point t = ctx.wait();
        const clock::time_point after = clock::now();

        // Still short of the target, else wait() rightly reports none
        if(after < target) REQUIRE(t == target);

        INFO("arm to after wait " << (after - target + (context::prewake - us(20))).count() << " us");
        REQUIRE(after - target < us(prompt_us));
    }

    // Near-now targets, the race the recheck after arming exists for: the
    // count can pass the alarm while it is being set.  Every wait() must
    // return promptly, whether on the alarm or because arm found it due
    {
        for(int i = 1; i <= 20; ++i)
        {
            ctx.arm(clock::now() + us(i));

            REQUIRE(timed_wait(ctx).took < prompt_us);
        }
    }

    // Zero disarms: an armed alarm which is then disarmed never wakes us
    {
        // Let any late wake from the near-now alarms land, and clear it
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(50));

        ctx.arm(clock::now() + us(30000));
        ctx.arm(clock::time_point());

        REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(100)) == 0);
    }

    // Disarmed, wait() returns right away rather than sleep
    {
        const waited w = timed_wait(ctx);

        REQUIRE(w.took < prompt_us);
        REQUIRE(w.t == context::none);
    }

    // A notify landing while wait() isn't sleeping stays pending, and the
    // next wait() which sleeps returns early on it, once
    {
        ctx.notify();

        ctx.arm(clock::now() + us(300000));
        REQUIRE(timed_wait(ctx).took < prompt_us);

        // Still armed: the alarm itself wakes the next one
        REQUIRE(timed_wait(ctx).took > prompt_us);
    }

    // Disarmed, wait_any() sleeps until a notify, here the backstop's at
    // 100 ms, rather than return right away
    {
        ctx.arm(clock::time_point());

        const waited w = timed_wait(ctx, [](context& c) { return c.wait_any(); }, 100000);

        INFO("wait_any took " << w.took << " us");
        REQUIRE(w.took > 90000);
        REQUIRE(w.took < 100000 + prompt_us);
        REQUIRE(w.t == context::none);
    }

    // A friend bit alone wakes a disarmed context, with or without an output.
    {
        constexpr uint32_t friend_bit = context::bit == 1u ? 2u : 1u;
        uint32_t notified = 0;

        ctx.notifier().notify<friend_bit>();
        timed_wait(ctx, [&](context& c) { return c.wait_any<friend_bit>(&notified); });
        REQUIRE(notified == friend_bit);

        ctx.notifier().notify<friend_bit>();
        const waited w = timed_wait(ctx, [](context& c) { return c.wait_any<friend_bit>(); });
        REQUIRE(w.took < prompt_us);
    }

    // A due arm makes wait_any() return right away, as wait()
    {
        ctx.arm(clock::now() - us(1000));

        const waited w = timed_wait(ctx, [](context& c) { return c.wait_any(); });

        REQUIRE(w.took < prompt_us);
        REQUIRE(w.t == context::none);
    }
}
