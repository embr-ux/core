#pragma once

#include <estd/policy/rfc.h>

namespace embr { namespace ux {

using rfc2119 = estd::internal::rfc::rfc2119;

namespace props {

/// Compile-time description of the property named by 'prop'.  Specialize this
/// (or use the EMBR_UX_PROPERTY macros in traits.h) for each property.
/// 'Traits' and the property name variables MUST live in embr::ux::props
template <const char* prop>
struct traits;

}

namespace property {

/// Changed event.
/// Through specialization compile-time typed 'to' and optionally 'from' member
/// variables are present.
/// changed<> is the generic type passed around when templates/specialization
/// isn't practical
template <const char* prop = nullptr, class Traits = props::traits<prop> >
class changed;

/// Downcasts generic changed to specialized changed<prop>
/// Asserts if invalid cast is detected
template <const char* prop>
constexpr const changed<prop>& cast(const changed<>& c);

/// Hosts variable associated with this 'prop' property
/// @tparam Verify optional explicit type indication of this property.  Not really needed
///     since traits gives us that, but is kind of a familiar convention and easy enough
///     to accommodate.
template <const char* prop, class Verify = void>
class variable;

/// Hosts the 'property_changed' event, which is agnostic to which particular
/// property is changing
/// @tparam Pool embr::mem pool backing the list of event handlers
/// @tparam pool optional global pool instance.  When nullptr, pool is passed in
///     at construction time
template <class Pool, Pool* pool = nullptr>
class provider;

}

}}
