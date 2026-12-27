#pragma once

#include "poller.h"

namespace embr::ux::scheduler {

/// Supply poll_one(time_point now) with any additional parameters after now.
template <class Clock>
class opportunistic : public poller_base
{
public:
    using time_point = typename Clock::time_point;

    /// Zero time point, meaning asleep, disarmed or not yet started
    static constexpr time_point none = time_point();

private:
    time_point last_run_{};

protected:
    constexpr opportunistic() = default;

public:
    /// Never requests a wake of its own
    constexpr time_point next() const { return none; }

    /// When poll_one last started, or zero if it never has.  Within poll_one this is
    /// the previous run, so the gap is 'now - last_run()'
    constexpr time_point last_run() const { return last_run_; }

    /// Straight call to poll_one on any wake
    constexpr bool due(time_point) const { return true; }

    /// Stamps last run
    void last_run(time_point now) { last_run_ = now; }
};

}
