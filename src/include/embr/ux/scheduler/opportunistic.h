#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void poll(time_type now)'
class opportunistic : public poller_base
{
    time_type last_run_{};

protected:
    constexpr opportunistic() = default;

public:
    /// Never requests a wake of its own
    constexpr time_type next() const { return time_type(); }

    /// When poll last started, or zero if it never has.  Within poll this is
    /// the previous run, so the gap is 'now - last_run()'
    constexpr time_type last_run() const { return last_run_; }

    /// Straight call to poll on any wake
    constexpr bool due(time_type) const { return true; }

    /// Stamps last run
    void ran(time_type now) { last_run_ = now; }
};

}
