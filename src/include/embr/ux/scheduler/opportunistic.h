#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_point now)'
template <class Clock>
class opportunistic : public poller_base
{
public:
    using time_point = typename Clock::time_point;

private:
    time_point last_run_{};

protected:
    constexpr opportunistic() = default;

public:
    /// Never requests a wake of its own
    constexpr time_point next() const { return time_point(); }

    /// When poll last started, or zero if it never has.  Within poll this is
    /// the previous run, so the gap is 'now - last_run()'
    constexpr time_point last_run() const { return last_run_; }

    /// Straight call to poll on any wake
    constexpr bool due(time_point) const { return true; }

    /// Nothing scheduled to take off
    void consume(time_point) {}

    /// Stamps last run
    void ran(time_point now) { last_run_ = now; }
};

}
