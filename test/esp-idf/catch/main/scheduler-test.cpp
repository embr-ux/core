#include <embr/ux/scheduler/idf.h>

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
// alarm fails the test rather than hanging it.  Timing checks are one sided
// and loose, since QEMU timing is finicky.

namespace {

// Wait this long for an alarm which ought to fire
constexpr TickType_t fire_timeout = pdMS_TO_TICKS(2000);

}

TEST_CASE("scheduler idf context")
{
    // Block scope, so 'clock' hides ::clock() from <time.h> rather than
    // clashing with it
    using clock = estd::chrono::esp_clock;
    using us = clock::duration;

    embr::ux::scheduler::idf::context ctx;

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

    // A target already passed wakes right away.  Alarm counts which have
    // passed never fire, so this is the notify path in arm
    {
        ctx.arm(clock::now() - us(1000));

        REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(200)) > 0);
    }

    // Near-now targets, the race the recheck after arming exists for: the
    // count can pass the alarm while it is being set.  Every one must wake
    {
        for(int i = 1; i <= 20; ++i)
        {
            ctx.arm(clock::now() + us(i));

            REQUIRE(ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(200)) > 0);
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
}
