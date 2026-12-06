#pragma once

#include "puller.h"

namespace embr::ux::scheduler {

template <class Derived>
class opportunistic : public puller<Derived>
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

    /// Straight call to pull on any wake, then stamp last run
    void wake(time_type now)
    {
        this->invoke(now);
        last_run_ = now;
    }
};

}
