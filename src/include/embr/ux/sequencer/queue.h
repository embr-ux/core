#pragma once

#include "fwd.h"

#include <estd/chrono.h>
#include <estd/functional.h>
#include <estd/internal/priority_queue.h>


namespace embr::ux::sequencer {

template <class S>
using function = estd::detail::v2::function<S, estd::detail::impl::function_virtual>;


class queue
{
    using function_type = function<void()>;
    using model_type = typename function_type::model_base;

public:
    // 100uS granularity = ~111h.  Plan to have a roaming starter point too, not
    // so much to avoid rollovers as to keep 'value' small, but rollover benefit
    // is welcome.
    using time_point = estd::chrono::duration<uint32_t, estd::ratio<1, 10000>>;

    struct value
    {
        static constexpr unsigned sz = 32;

        uint8_t raw[sz];
        time_point due;

        model_type* model() { return reinterpret_cast<model_type*>(raw); }

        value(const value&) = delete;
        value(value&& move_from) :
            due{move_from.due}
        {
            move_from.model()->move_to(raw, sz);
        }

        value& operator=(value&& move_from)
        {
            due = move_from.due;
            move_from.model()->move_to(raw, sz);
            return *this;
        }

        template <class F>
        value(estd::in_place_t, time_point due, F&& f) :
            due{due}
        {
            function_type::place_model(raw, std::forward<F>(f));
        }

        constexpr bool operator<(const value& compare_to) const
        {
            return due < compare_to.due;
        }

        /*
        friend constexpr void swap(
            value& lhs,
            value& rhs)
        {

        }   */
    };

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
};

}

namespace estd {

// 06DEC26 MB DEBT: Swapping like this really a bummer.  Unsure if we can
// really optimize this.  We will see.
template <>
void swap(
    embr::ux::sequencer::queue::value& lhs,
    embr::ux::sequencer::queue::value& rhs)
{
    embr::ux::sequencer::queue::value temp(std::move(lhs));

    lhs = std::move(rhs);
    rhs = std::move(temp);
}

}