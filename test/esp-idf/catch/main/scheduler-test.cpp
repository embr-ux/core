#include <embr/ux/scheduler/idf.h>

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

// wait() under a one shot backstop notify 2 s out
// @return how long wait() took, in microseconds
int64_t timed_wait(context& ctx)
{
    esp_timer_handle_t backstop = nullptr;
    esp_timer_create_args_t args{};

    args.callback = [](void* arg) { static_cast<context*>(arg)->notify(); };
    args.arg = &ctx;
    args.name = "backstop";

    ESP_ERROR_CHECK(esp_timer_create(&args, &backstop));
    ESP_ERROR_CHECK(esp_timer_start_once(backstop, 2000000));

    const int64_t start = esp_timer_get_time();

    ctx.wait();

    const int64_t took = esp_timer_get_time() - start;

    // Fails harmlessly once the backstop has already fired
    esp_timer_stop(backstop);
    ESP_ERROR_CHECK(esp_timer_delete(backstop));

    return took;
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
    // alarm counts which have passed never fire.  wait() returns right away
    {
        ctx.arm(clock::now() - us(1000));

        REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20)) == 0);
        REQUIRE(timed_wait(ctx) < prompt_us);
    }

    // Near-now targets, the race the recheck after arming exists for: the
    // count can pass the alarm while it is being set.  Every wait() must
    // return promptly, whether on the alarm or because arm found it due
    {
        for(int i = 1; i <= 20; ++i)
        {
            ctx.arm(clock::now() + us(i));

            REQUIRE(timed_wait(ctx) < prompt_us);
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
        REQUIRE(timed_wait(ctx) < prompt_us);
    }

    // A notify landing while wait() isn't sleeping stays pending, and the
    // next wait() which sleeps returns early on it, once
    {
        ctx.notify();

        ctx.arm(clock::now() + us(300000));
        REQUIRE(timed_wait(ctx) < prompt_us);

        // Still armed: the alarm itself wakes the next one
        REQUIRE(timed_wait(ctx) > prompt_us);
    }
}
