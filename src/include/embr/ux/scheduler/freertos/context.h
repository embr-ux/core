#pragma once

#include "notifier.h"
#include "../context.h"

#include <estd/chrono.h>

namespace embr::ux::scheduler::freertos {

namespace internal {

// Notifier wrapper.  Handy since it's not templated so eventually (once it
// graduates from internal) people can use this directly without idf/clock
// dependencies
class context
{
protected:
    freertos::notifier notifier_{};

public:
    static constexpr uint32_t bit = freertos::notifier::bit;

    /// The notifier underneath, for anything the forwards above don't cover
    freertos::notifier& notifier() { return notifier_; }

    /// Binds the calling task as the one that sleeps in wait() and gets
    /// notified.  Call from the task that runs the loop, unless it was made
    /// by freertos::notifier::start, which does this for you
    void attach() { notifier_.attach(); }

    /// Wakes the loop from task context, e.g. after another task reschedules
    /// a poller.  Wakes a sleeping wait().  One landing while wait() isn't
    /// sleeping stays pending, and the next wait() that sleeps returns early
    /// once
    void notify() { notifier_.notify(); }
};

}

template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
class context : public scheduler::context<Clock>, public internal::context
{
    using base_type = scheduler::context<Clock>;

public:
    using typename base_type::clock;
    using typename base_type::time_point;
    using base_type::none;

    /// Microseconds spelled out, rather than duration, which may not stay so
    using prewake_type = estd::chrono::duration<uint32_t, estd::micro>;

    /// How early the alarm fires ahead of the armed time.  Never spun away
    /// here: wait() reports the armed time and the caller decides.  Fixed at
    /// build time by Kconfig, see its help for the accuracy versus spin-wait
    /// tradeoff
    static constexpr prewake_type prewake = prewake_type(CONFIG_EMBR_UX_SCHEDULER_PREWAKE_US);

protected:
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

    /// Identify upcoming target timestamp wanting a spinwait, if any.
    /// Primarily used in context of prewake.
    /// @return armed_ if now within prewake ahead of it, otherwise zero
    time_point next_target() const;

public:
    constexpr uint32_t notified() const { return notified_; } 
    constexpr void notified(uint32_t v) { notified_ = v; } 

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
    time_point wait() { notified_ = 0; return wait<friend_bits>(&notified_); }

    template <uint32_t friend_bits = 0>
    time_point wait_any() { notified_ = 0; return wait_any<friend_bits>(&notified_); }

    constexpr bool due() const { return due_; }
};

}
