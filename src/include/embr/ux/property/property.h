#pragma once

#include "fwd.h"
#include "traits.h"

#include <estd/type_traits.h>

#include <utility>

namespace embr::ux::property {

/// See fwd.h for class documentation
template <const char* prop, class Verify>
class property
{
public:
    static constexpr const char* name = prop;

    using traits = props::traits<prop>;

    static_assert(traits::is_specialized, "Property is missing its traits");

    using value_type = typename traits::type;

    static_assert(
        estd::is_void<Verify>::value ||
        estd::is_same<value_type, Verify>::value,
        "Verify does not match traits::type");

private:
    // We don't prefer value-init like this, we do it because
    // otherwise 'set' comparison may likely depend on undefined value
    value_type value_{};

public:
    property() = default;

    template <class T>
    explicit constexpr property(T&& value) :
        value_{std::forward<T>(value)}
    {}

    /// Mates to provider::set.  Assigns and notifies only on change
    template <class Provider, class T>
    void set(Provider* pp, T&& value);

    constexpr const value_type& value() const { return value_; }

    constexpr operator const value_type&() const { return value_; }
};

}
