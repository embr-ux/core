#pragma once

#include <embr/service/v2/enum.h>

#include "property.h"
#include "property/freertos.h"

namespace embr { namespace ux {

namespace props {

EMBR_UX_NAMED_PROPERTY(service_state, "embr.service.state",
    embr::service::v2::detail::service::substates)

}

/// Service whose state is a property, so that state changes arrive via
/// provider::property_changed as changed<props::service_state>
/// @tparam Pool see property::provider
template <class Pool, Pool* pool = nullptr>
class service :
    public property::provider<Pool, pool>,
    public embr::service::v2::detail::service
{
    typedef property::provider<Pool, pool> provider_type;
    typedef embr::service::v2::detail::service base_type;

    const char* name_;

    property::property<props::service_state> substate_;

public:
    // DEBT: Seems we'd want embr to make these public from the get go
    using typename base_type::states;
    using typename base_type::substates;

    constexpr substates substate() const { return substate_; }
    constexpr states state() const { return base_type::state(substate()); }

    constexpr const char* name() const { return name_; }

protected:
    /// @param name optional, not copied
    /// @param args passed through to provider
    template <class ...Args>
    constexpr explicit service(const char* name = nullptr, Args&&...args) :
        provider_type(std::forward<Args>(args)...),
        name_(name)
    {}

    /// Assigns and notifies only on change
    void state(substates s)
    {
        provider_type::set(substate_, s);
    }
};

template <class Pool, Pool* pool>
constexpr bool is_started(const service<Pool, pool>& s)
{
    return s.state() == service<Pool, pool>::Started;
}

#if FEATURE_EMBR_GLOBAL_GC
namespace freertos {

/// service bound to embr's FreeRTOS global gc pool
typedef ux::service<property::freertos::global_pool_type, &mem::freertos::global_pool> service;

}
#endif

}}
