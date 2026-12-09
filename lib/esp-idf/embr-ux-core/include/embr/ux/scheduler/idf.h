#pragma once

#include <sdkconfig.h>

#include <embr/ux/scheduler/context.h>
#include <embr/ux/scheduler/freertos.h>

#include <embr/platform/esp-idf/gptimer.h>

#include <estd/chrono.h>

namespace embr::ux::scheduler::idf {

/// context on esp_timer time, which arms an esp-idf gptimer to wake the loop.
/// Fine granularity: the alarm fires an ISR which notifies the task running
/// the loop.  With CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US the alarm fires that
/// much early, and wait() hands back the armed time so the caller may
/// busy-wait the rest of the way, or not, see prewake_us.  The loop looks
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
///     while(t != time_point() && clock::now() < t) {}
///
/// and runs in a task bootstrapped with
///
///     void loop(idf::context& ctx);
///     freertos::notifier::start<idf::context, loop>(ctx, "loop", 4096, priority);
class context : public scheduler::context<estd::chrono::esp_clock>
{
    using clock_type = estd::chrono::esp_clock;

    freertos::notifier notifier_{};
    esp_idf::gptimer gptimer_{};

    /// What arm() was last asked for, which wait() reports.  Zero means the
    /// gptimer alarm is disarmed.  Nonzero doesn't promise it's still armed,
    /// since a fired alarm disarms itself in hardware.  Only the loop task
    /// touches it
    time_point armed_{};

    // TODO: Could be IRAM_ATTR, with notify_from_isr inlined, to keep flash
    // out of the alarm ISR
    static bool on_alarm(gptimer_handle_t, const gptimer_alarm_event_data_t*, void* user_ctx)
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
    context() = default;

    // The gptimer alarm callback holds a pointer to this context, so it must
    // never relocate
    context(const context&) = delete;
    context(context&&) = delete;
    context& operator=(const context&) = delete;
    context& operator=(context&&) = delete;

    static constexpr uint32_t resolution_hz = 1000000;

    /// How early the alarm fires ahead of the armed time.  Never spun away
    /// here: wait() reports the armed time and the caller decides.  Fixed at
    /// build time by Kconfig, see its help for the accuracy versus spin-wait
    /// tradeoff
    static constexpr uint32_t prewake_us = CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US;

    static_assert(clock_type::period::num == 1 &&
        clock_type::period::den == resolution_hz,
        "esp_clock is microseconds, so the gptimer must run at 1 MHz");

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  Call from the task that runs the loop, unless it was made
    /// by freertos::notifier::start, which does this for you
    void attach() { notifier_.attach(); }

    /// Sleeps until the alarm or notify().  Never busy-waits
    /// @return the armed time if woken within prewake_us ahead of it, which a
    /// caller wanting to run on the mark spins out itself.  Otherwise zero:
    /// no prewake, disarmed, already past, or woken further out than the
    /// prewake, e.g. by notify() from another task
    time_point wait() const;

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller
    void notify() { notifier_.notify(); }

    /// The notifier underneath, for anything the forwards above don't cover
    freertos::notifier& notifier() { return notifier_; }

    /// Creates, enables and starts the gptimer.  Call before anything arms it
    esp_err_t init();

    /// Wakes the loop at 'next' less prewake_us, or disarms when zero.  Past
    /// due, or within prewake_us of due, wakes it right away.  wait() then
    /// reports 'next' for any remainder
    /// @param next esp_timer time, typically from elected()
    void arm(time_point next);

    time_point arm_and_wait()
    {
        arm(elected());
        return wait();
    }

    /// Closes the previous pass and opens the next: sleeps until the elected
    /// time or a notify, though not before the first pass.  With nothing
    /// scheduled it disarms and returns right away, which makes a busy loop,
    /// so the caller manages the watchdog
    /// @return the new pass's time, as start()
    time_point cycle()
    {
        if(now() != time_point())
        {
            if(elected() != time_point()) arm_and_wait();
            else arm(time_point());
        }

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
