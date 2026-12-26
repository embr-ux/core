#pragma once

#include <sdkconfig.h>

#include <embr/ux/scheduler/context.h>
#include <embr/ux/scheduler/freertos/context.h>
#include <embr/ux/scheduler/freertos/notifier.h>

#include <embr/platform/esp-idf/gptimer.h>

#include <estd/chrono.h>

namespace embr::ux::scheduler::idf {

/// context on esp_timer time, which arms an esp-idf gptimer to wake the loop.
/// Fine granularity: the alarm fires an ISR which notifies the task running
/// the loop.  With CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US the alarm fires that
/// much early, and wait() hands back the armed time so the caller may
/// busy-wait the rest of the way, or not, see prewake.  The loop looks
/// like:
///
///     ctx.start();
///     ctx.poll_one(a);
///     ctx.arm(ctx.elected());
///     ctx.wait();
///
/// or, spinning out a prewake:
///
///     const time_point t = ctx.wait();
///     while(t != ctx.none && clock::now() < t) {}
///
/// With nothing scheduled, or something already due, wait() returns right
/// away rather than sleep, so such a loop spins.  One that would rather sleep
/// until another task notifies it calls wait_any() instead.
///
/// and runs in a task bootstrapped with
///
///     void loop(idf::context& ctx);
///     freertos::notifier::start<idf::context, loop>(ctx, "loop", 4096, priority);
class context : public scheduler::freertos::context<estd::chrono::esp_clock>
{
    esp_idf::gptimer gptimer_{};

    /// Disarms the gptimer alarm and zeroes armed_, unless already zero
    void disarm();

    // TODO: Could be IRAM_ATTR, with notify_from_isr inlined, to keep flash
    // out of the alarm ISR
#ifdef CONFIG_GPTIMER_ISR_HANDLER_IN_IRAM
    static bool IRAM_ATTR on_alarm(
#else
    static bool on_alarm(
#endif
        gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
    {
        return static_cast<context*>(user_ctx)->notifier_.notify_from_isr();
    }

    struct create_tag {};

    /// What create() returns: initialized and attached to the calling task
    explicit context(create_tag)
    {
        ESP_ERROR_CHECK(init());
        attach();
    }

public:
    //static constexpr UBaseType_t index = freertos::notifier::index;

    context() = default;

    // The gptimer alarm callback holds a pointer to this context, so it must
    // never relocate
    context(const context&) = delete;
    context(context&&) = delete;
    context& operator=(const context&) = delete;
    context& operator=(context&&) = delete;

    static constexpr uint32_t resolution_hz = 1000000;

    static_assert(clock::period::num == 1 &&
        clock::period::den == resolution_hz,
        "esp_clock is microseconds, so the gptimer must run at 1 MHz");

    /// Creates, enables and starts the gptimer.  Call before anything arms it
    esp_err_t init();

    /// Wakes the loop at 'next' less prewake, or disarms when zero.  Past
    /// due, or within prewake of due, arms nothing and the next wait()
    /// returns right away, reporting 'next' for any remainder
    /// @param next esp_timer time, typically from elected()
    void arm(time_point next);

    template <uint32_t friend_bits = 0>
    time_point arm_and_wait()
    {
        arm(elected());
        return wait<friend_bits>();
    }

    /// Closes the previous pass and opens the next: sleeps until the elected
    /// time or a notify, though not before the first pass.  With nothing
    /// scheduled it disarms and returns right away, which makes a busy loop,
    /// so the caller manages the watchdog
    /// @return the new pass's time, as start()
    template <uint32_t friend_bits = 0>
    time_point cycle()
    {
        if(now() != none) arm_and_wait<friend_bits>();

        return start();
    }

    /// Inits and attaches to the calling task.  Returns a prvalue, which
    /// C++17 guarantees is never copied or moved
    static context create()
    {
        return context(create_tag{});
    }
};

using periodic = scheduler::periodic<estd::chrono::esp_clock>;

}
