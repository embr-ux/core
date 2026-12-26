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
    using clock_type = estd::chrono::esp_clock;

    freertos::notifier notifier_{};
    esp_idf::gptimer gptimer_{};

    /// What arm() last asked for, which wait() reports.  Zero means
    /// disarmed, and wait() doesn't sleep.  Nonzero doesn't promise the alarm
    /// is still armed, since a fired alarm disarms itself in hardware.  Only
    /// the loop task touches it
    time_point armed_{};

    // TODO: Filter by CONFIG_EMBR_UX_SCHEDULER_NOTIFIED_VALUE
    uint32_t notified_{};
    /// arm() found armed_ already due, its alarm time past or the count past
    /// the target, so the next wait() doesn't sleep.  wait() clears it
    bool due_ = false;

    /// Disarms the gptimer alarm and zeroes armed_, unless already zero
    void disarm();

    /// Identify upcoming target timestamp wanting a spinwait, if any.
    /// Primarily used in context of prewake.
    /// @return armed_ if now within prewake ahead of it, otherwise zero
    time_point next_target() const;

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
    static constexpr UBaseType_t index = freertos::notifier::index;
    static constexpr uint32_t bit = freertos::notifier::bit;

    context() = default;

    // The gptimer alarm callback holds a pointer to this context, so it must
    // never relocate
    context(const context&) = delete;
    context(context&&) = delete;
    context& operator=(const context&) = delete;
    context& operator=(context&&) = delete;

    static constexpr uint32_t resolution_hz = 1000000;

    /// Microseconds spelled out, rather than duration, which may not stay so
    using prewake_type = estd::chrono::duration<uint32_t, estd::micro>;

    /// How early the alarm fires ahead of the armed time.  Never spun away
    /// here: wait() reports the armed time and the caller decides.  Fixed at
    /// build time by Kconfig, see its help for the accuracy versus spin-wait
    /// tradeoff
    static constexpr prewake_type prewake = prewake_type(CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US);

    static_assert(clock_type::period::num == 1 &&
        clock_type::period::den == resolution_hz,
        "esp_clock is microseconds, so the gptimer must run at 1 MHz");

    constexpr uint32_t notified() const { return notified_; } 
    constexpr void notified(uint32_t v) { notified_ = v; } 

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  Call from the task that runs the loop, unless it was made
    /// by freertos::notifier::start, which does this for you
    void attach() { notifier_.attach(); }

    /// Sleeps until the alarm or notify().  Returns right away instead when
    /// disarmed, or when arm() found its time already due.  Never busy-waits.
    /// Not blocking when disarmed suits a loop with other work to do.  To
    /// sleep with nothing armed until another task notifies, see wait_any()
    /// @return the armed time if woken, or found due, within prewake ahead
    /// of it, which a caller wanting to run on the mark spins out itself.
    /// Otherwise zero: no prewake, disarmed, already past, or woken further
    /// out than the prewake, e.g. by notify() from another task
    /// @param notified receives the wake's notification value.  Start it at 0: left untouched when no wait occurs
    template <uint32_t friend_bits = 0>
    time_point wait(uint32_t* notified);

    /// As wait(), but sleeps even when disarmed.  Wakes on anything which
    /// notifies this context: its own alarm or any notify().  "Any" means
    /// any source, not any of several events or bits.  Still returns right
    /// away when arm() found its time already due.  Suits an event-driven
    /// loop which has nothing else to do
    /// @return as wait(), so zero when disarmed
    /// @param notified receives the wake's notification value.  Start it at 0: left untouched when no wait occurs
    template <uint32_t friend_bits = 0>
    time_point wait_any(uint32_t* notified);

    template <uint32_t friend_bits = 0>
    time_point wait() { notified_ = 0; return wait(&notified_); }

    template <uint32_t friend_bits = 0>
    time_point wait_any() { notified_ = 0; return wait_any(&notified_); }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller.  Wakes a sleeping wait().  One landing while wait() isn't
    /// sleeping stays pending, and the next wait() that sleeps returns early
    /// once
    void notify() { notifier_.notify(); }

    /// The notifier underneath, for anything the forwards above don't cover
    freertos::notifier& notifier() { return notifier_; }

    /// Creates, enables and starts the gptimer.  Call before anything arms it
    esp_err_t init();

    /// Wakes the loop at 'next' less prewake, or disarms when zero.  Past
    /// due, or within prewake of due, arms nothing and the next wait()
    /// returns right away, reporting 'next' for any remainder
    /// @param next esp_timer time, typically from elected()
    void arm(time_point next);

    time_point arm_and_wait(uint32_t* notified = nullptr)
    {
        arm(elected());
        return wait(notified);
    }

    /// Closes the previous pass and opens the next: sleeps until the elected
    /// time or a notify, though not before the first pass.  With nothing
    /// scheduled it disarms and returns right away, which makes a busy loop,
    /// so the caller manages the watchdog
    /// @return the new pass's time, as start()
    time_point cycle(uint32_t* notified = nullptr)
    {
        if(now() != none) arm_and_wait(notified);

        return start();
    }

    /// Inits and attaches to the calling task.  Returns a prvalue, which
    /// C++17 guarantees is never copied or moved
    static context create()
    {
        return context(create_tag{});
    }

    constexpr bool due() const { return due_; }
};

using periodic = scheduler::periodic<estd::chrono::esp_clock>;

}
