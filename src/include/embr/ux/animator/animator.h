#pragma once

#include "base.h"

namespace embr::ux::animator {

/// Turns elapsed time into eased progress 0..1 as a Scalar.  Subclasses
/// supply the curve via ease(); see curves.h for the stock ones.  What the
/// progress drives, e.g. via lerp(), is entirely up to the caller
template <class TimePoint, class Scalar>
class animator : public animator_base<TimePoint>
{
    using base_type = animator_base<TimePoint>;
    using typename base_type::states;

protected:
    constexpr animator(duration duration, loop_modes mode = loop_modes::once) :
        base_type(duration, mode)
    {}

public:
    using typename base_type::time_point;

    virtual ~animator() = default;

    /// Shapes linear progress t, 0..1, into eased progress, also 0..1
    virtual Scalar ease(Scalar t) const = 0;

    /// Eased progress at 'now'.  A once animation which reaches its end
    /// returns ease(1) and stops running.
    ///
    /// When not running, nothing advances and the animation holds where its
    /// lifecycle leaves it: ease(1) once a once animation has finished, so a
    /// target stays at its end value, and ease(0) when it was never started
    /// or was stopped, so a target sits at its start value
    Scalar poll_one(TimePoint now)
    {
        switch(this->state())
        {
            case states::idle:      return ease(Scalar(0));
            case states::finished:  return ease(Scalar(1));
            case states::running:   break;
        }

        // Unsigned subtraction stays correct across time_point wraparound.
        // Read back as signed so a 'now' slightly before start clamps to 0
        const uint32_t raw = base_type::narrow(now).time_since_epoch().count() -
            this->started().time_since_epoch().count();
        const int32_t elapsed = static_cast<int32_t>(raw);

        const int32_t length_count = this->length().count();
        int32_t position = elapsed < 0 ? 0 : elapsed;

        switch(this->mode())
        {
            case loop_modes::once:
                if(position >= length_count)
                {
                    this->finish();
                    return ease(Scalar(1));
                }
                break;

            case loop_modes::repeat:
                position %= length_count;
                break;

            case loop_modes::ping_pong:
                position %= length_count * 2;
                if(position > length_count)     position = length_count * 2 - position;
                break;
        }

        return ease(Scalar(position) / Scalar(length_count));
    }
};

}
