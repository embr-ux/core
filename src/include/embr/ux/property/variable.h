#pragma once

#include <estd/type_traits.h>
#include <utility>

#include "fwd.h"
#include "traits.h"

namespace embr { namespace ux { namespace property {

/// See fwd.h for class documentation
template <const char* prop, class Verify>
class variable
{
public:
    static constexpr const char* name = prop;

    typedef props::traits<prop> traits;

    static_assert(traits::is_specialized, "Property is missing its traits");

    typedef typename traits::type value_type;

    static_assert(
        estd::is_void<Verify>::value ||
        estd::is_same<value_type, Verify>::value,
        "Verify does not match traits::type");

private:
    // We don't prefer value-init like this, we do it because
    // otherwise 'set' comparison may likely depend on undefined value
    value_type value_{};

public:
    variable() = default;

    template <class T>
    explicit constexpr variable(T&& value) :
        value_{std::forward<T>(value)}
    {}

    /// Mates to provider::set.  Assigns and notifies only on change
    template <class Provider, class T>
    void set(Provider* pp, T&& value);

    constexpr const value_type& value() const { return value_; }

    constexpr operator const value_type&() const { return value_; }
};

}}}
