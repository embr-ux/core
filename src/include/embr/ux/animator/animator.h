#pragma once

#include "base.h"
#include "easing.h"

namespace embr::ux::animator {

/// Turns elapsed time into eased progress 0..1 as a Scalar and hands it to
/// apply().  Subclass and write the target in apply(), e.g. with lerp()
template <class Scalar>
class animator : public animator_base
{
public:
    using easing_fn = Scalar (*)(Scalar);

private:
    easing_fn easing_;

protected:
    constexpr animator(duration duration,
        easing_fn easing = &easing::linear<Scalar>,
        loop_modes mode = loop_modes::once) :
        animator_base(duration, mode),
        easing_(easing)
    {}

    /// Receives eased progress 0..1
    virtual void apply(Scalar t) = 0;

public:
    /// Starts (or restarts) at 'now' and applies the start value
    void start(time_point now) override
    {
        begin(now);
        apply(easing_(Scalar(0)));
    }

    constexpr easing_fn easing() const { return easing_; }

    void easing(easing_fn easing) { easing_ = easing; }

    void step(time_point now) override
    {
        if(!running())  return;

        const time_point::duration one_pass = length();
        time_point::duration elapsed = now - started();

        if(elapsed < time_point::duration::zero())
            elapsed = time_point::duration::zero();

        const int64_t length_count = one_pass.count();
        int64_t position = elapsed.count();
        bool finished = false;

        switch(mode())
        {
            case loop_modes::once:
                if(position >= length_count)
                {
                    position = length_count;
                    finished = true;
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

        const Scalar t = Scalar(position) / Scalar(length_count);

        apply(easing_(t));

        if(finished)    stop();
    }
};

}
