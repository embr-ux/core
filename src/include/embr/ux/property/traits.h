#pragma once

#include <estd/type_traits.h>

#include "fwd.h"

namespace embr { namespace ux { namespace props {

// "inline" part of "inline constexpr const char" is critical so that
// compile-time pointer addresses don't vary per TU
/// @param var_name property name variable, scoped to this namespace::props
/// @param prop string representation of property name.  This is what is
///     specialized on and is tolerant of duplicates due to above TU behavior
/// @param var_type
#define EMBR_UX_NAMED_PROPERTY(var_name, prop, var_type)    \
inline constexpr const char var_name[] = prop;              \
template <> struct traits<var_name> :                       \
    traits_base { typedef var_type type; };

// Named properties are purely stylistic.  If you prefer more succinct,
// system can use variable name as 'prop' just fine
#define EMBR_UX_PROPERTY(var_name, var_type)    \
    EMBR_UX_NAMED_PROPERTY(var_name, #var_name, var_type)

template <const char* prop>
struct traits
{
    static constexpr bool is_specialized = false;
    static constexpr const char* name = prop;

    /// Indicates whether a changed event supports:
    /// 1. must_not = no 'from' variable
    /// 2. should_not, may, should = estd::optional<type> 'from' variable
    /// 3. must = 'from' variable
    static constexpr rfc2119 has_from = rfc2119::may;
};

struct traits_base
{
    typedef rfc2119 rfc;

    static constexpr bool is_specialized = true;

    /// Sanity check of a changed event, a stand-in for the RTTI we might not have
    template <class ...Args>
    static constexpr bool invariant(Args&&...)
    {
        return true;
    }

    static constexpr rfc has_from = rfc::should;
};

template <class T, rfc2119 has_from_ = rfc2119::should>
struct simple_traits : traits_base, estd::type_identity<T>
{
    static constexpr rfc has_from = has_from_;
};

}}}
