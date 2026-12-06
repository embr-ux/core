#pragma once

#include "puller.h"

namespace embr::ux::scheduler {

/// Inherit and supply 'void pull(time_type now)'
class opportunistic : public puller_base
{
    time_type last_run_ = 0;

protected:
    constexpr opportunistic() = default;

public:
    /// Never requests a wake of its own
    constexpr time_type next() const { return 0; }

    /// When pull last started, or zero if it never has.  Within pull this is
    /// the previous run, so the gap is 'now - last_run()'
    constexpr time_type last_run() const { return last_run_; }

    /// Straight call to pull on any wake
    constexpr bool due(time_type) const { return true; }

    /// Stamps last run
    void ran(time_type now) { last_run_ = now; }
};

}
