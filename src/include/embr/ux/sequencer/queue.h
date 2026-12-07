#pragma once

#include "fwd.h"

#include <estd/chrono.h>
#include <estd/cstdint.h>
#include <estd/functional.h>
#include <estd/internal/priority_queue.h>

#include <cassert>
#include <utility>


namespace embr::ux::sequencer {

template <class S>
using function = estd::detail::v2::function<S, estd::detail::impl::function_virtual>;


struct context
{
    // 100uS granularity = ~111h.  Plan to have a roaming starter point too, not
    // so much to avoid rollovers as to keep 'value' small, but rollover benefit
    // is welcome.
    using time_point = estd::chrono::duration<uint32_t, estd::ratio<1, 10000>>;

    time_point due;
};



class queue
{
    using function_type = function<void(context*)>;
    using model_type = typename function_type::model_base;
    using time_point = typename context::time_point;

    // For eventual mitigation of rollovers, unused
    using offset_type = estd::chrono::duration<uint16_t, estd::ratio<3600>>;

public:

    struct value
    {
        static constexpr unsigned sz = 32;

        alignas(model_type) uint8_t raw[sz];
        time_point due;

        model_type* model() { return reinterpret_cast<model_type*>(raw); }

        // move_to move constructs into raw and leaves move_from's model alive
        // (moved from), so each value always holds exactly one model to destroy
        value(const value&) = delete;
        value(value&& move_from) :
            due{move_from.due}
        {
            move_from.model()->move_to(raw, sz);
        }

        value& operator=(value&& move_from)
        {
            if(this == &move_from)  return *this;

            model()->destroy();
            due = move_from.due;
            move_from.model()->move_to(raw, sz);
            return *this;
        }

        ~value()
        {
            model()->destroy();
        }

        template <class F>
        value(estd::in_place_t, time_point due, F&& f) :
            due{due}
        {
            function_type::place_model(raw, std::forward<F>(f));
        }

        constexpr bool operator<(const value& compare_to) const
        {
            return due > compare_to.due;
        }

        /*
        friend constexpr void swap(
            value& lhs,
            value& rhs)
        {

        }   */
    };

    using pointer = value*;
    using reference = value&;

    estd::layer1::priority_queue<value, 10> queue_;

public:

    template <class F>
    bool emplace(time_point due, F&& f)
    {
        static constexpr unsigned model_size = sizeof(function_type::model<F>);

        // 06DEC26 MB DEBT: Do a redirect to embr::mem function at this point
        static_assert(model_size <= value::sz);

        queue_.emplace(estd::in_place_t{}, due, std::forward<F>(f));
        return true;
    }

    constexpr bool empty() const { return queue_.empty(); }

    value& top() { return queue_.top(); }

    void poll_one(time_point now, context* ctx)
    {
        if(empty()) return;

        reference top = queue_.top();

        if(now >= top.due)
        {
            ctx->due = top.due;
            top.model()->operator()(ctx);
            bool requeue = ctx->due != top.due;
            if(requeue)
            {
                assert(ctx->due > top.due);  // No reverse time travel 4u

                // 06DEC26 MB DEBT: There is a magic way to rewrite top.due in-place and
                // force a push that way.  For now we'll be crude and just copy and repush
                value temp = std::move(top);
                temp.due = ctx->due;
                queue_.pop();
                queue_.push(std::move(temp));
            }
            else
                queue_.pop();
        }
    }

    void poll_one(time_point now)
    {
        context ctx;
        poll_one(now, &ctx);
    }
};

}

namespace estd {

// 06DEC26 MB DEBT: Swapping like this really a bummer.  Unsure if we can
// really optimize this.  We will see.  Also:
// https://github.com/malachi-iot/estdlib/issues/176 would implement this as standard
// behavior, and should be that way.  My estd::swap predates c++11 compliance I think
// Finally, ADL hungrily grabs stock estd::swap it seems if we feed this any kind of
// template parameter, interrupting any queue<Context> trickery
template <>
inline void swap(
    embr::ux::sequencer::queue::value& lhs,
    embr::ux::sequencer::queue::value& rhs)
{
    embr::ux::sequencer::queue::value temp(std::move(lhs));

    lhs = std::move(rhs);
    rhs = std::move(temp);
}

}