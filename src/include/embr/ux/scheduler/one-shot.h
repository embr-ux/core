#pragma once

#include "puller.h"

namespace embr::ux::scheduler {

template <class Derived>
class one_shot : public puller<Derived>
{
    time_type next_ = 0;

protected:
    constexpr one_shot() = default;

public:
    /// Timestamp of the pending pull, or zero when asleep
    constexpr time_type next() const { return next_; }

    /// Quasi-re-entrant: pull may call this to reschedule itself, since next
    /// is cleared before pull runs.  Not thread safe
    /// @param when zero cancels
    void schedule(time_type when) { next_ = when; }

    /// Zeroing next is all it takes
    void cancel() { next_ = 0; }

    /// Pulls if due, once
    void wake(time_type now)
    {
        if(next_ == 0 || next_ > now) return;

        next_ = 0;
        this->invoke(now);
    }
};

}
