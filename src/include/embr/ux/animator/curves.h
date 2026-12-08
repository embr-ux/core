#pragma once

#include "animator.h"
#include "easing.h"

namespace embr::ux::animator {

// Stock animators, one per easing:: curve.  Each simply forwards ease() to
// the matching free function.  TimePoint is the caller's, as for animator

template <class TimePoint, class Scalar>
class linear : public animator<TimePoint, Scalar>
{
public:
    constexpr explicit linear(duration duration, loop_modes mode = loop_modes::once) :
        animator<TimePoint, Scalar>(duration, mode)
    {}

    Scalar ease(Scalar t) const override { return easing::linear(t); }
};

template <class TimePoint, class Scalar>
class in : public animator<TimePoint, Scalar>
{
public:
    constexpr explicit in(duration duration, loop_modes mode = loop_modes::once) :
        animator<TimePoint, Scalar>(duration, mode)
    {}

    Scalar ease(Scalar t) const override { return easing::in(t); }
};

template <class TimePoint, class Scalar>
class out : public animator<TimePoint, Scalar>
{
public:
    constexpr explicit out(duration duration, loop_modes mode = loop_modes::once) :
        animator<TimePoint, Scalar>(duration, mode)
    {}

    Scalar ease(Scalar t) const override { return easing::out(t); }
};

template <class TimePoint, class Scalar>
class in_out : public animator<TimePoint, Scalar>
{
public:
    constexpr explicit in_out(duration duration, loop_modes mode = loop_modes::once) :
        animator<TimePoint, Scalar>(duration, mode)
    {}

    Scalar ease(Scalar t) const override { return easing::in_out(t); }
};

}
