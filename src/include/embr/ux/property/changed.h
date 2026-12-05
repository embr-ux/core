#pragma once

#include <cassert>

#include <estd/optional.h>
#include <estd/type_traits.h>
#include <utility>

#include "fwd.h"
#include "traits.h"

namespace embr { namespace ux {

namespace internal {

template <class String>
class named
{
public:
    String name;

protected:
    template <class String2>
    explicit constexpr named(const String2& name) :
        name(name)
    {}
};

}

namespace property {

namespace internal {

template <class Traits, bool has_from>
class changed;

/// Specialization of 'changed' with only 'to' indicator
template <class Traits>
class changed<Traits, false>
{
public:
    typedef Traits traits;
    typedef typename traits::type value_type;

    value_type to;

protected:
    template <class T>
    constexpr explicit changed(T&& to) :
        to(std::forward<T>(to))
    {}
};

/// Specialization of 'changed' with 'from' and 'to' indicator
template <class Traits>
class changed<Traits, true> : public changed<Traits, false>
{
    typedef changed<Traits, false> base_type;

public:
    typedef rfc2119 rfc;
    typedef Traits traits;
    typedef typename traits::type value_type;

    // Not all properties need support a 'has_from' in the change event, but if
    // we specialize on this particular changed event then a minimum is required
    static_assert(traits::has_from > rfc::must_not, "'from' must be supported");

    // Property may register its from as optional, in which case our from_type
    // follows suit and is optional too
    typedef typename estd::conditional<
        (traits::has_from >= rfc::should),
        value_type,
        estd::optional<value_type> >::type from_type;

    from_type from;

    // Primarily to help with a corruption check if not using RTTI
    constexpr bool invariant() const
    {
        return traits::invariant(from, base_type::to);
    }

    template <class To>
    constexpr explicit changed(To&& to) :
        base_type(std::forward<To>(to))
    {
        // Only permit if from_type is optional
        static_assert(traits::has_from < rfc::should, "'from' is mandatory");
    }

    template <class From, class To>
    constexpr explicit changed(From&& from, To&& to) :
        base_type(std::forward<To>(to)),
        from(std::forward<From>(from))
    {}
};

}

/// Generic changed event
template <>
class changed<nullptr> : public ux::internal::named<const char*>
{
    typedef ux::internal::named<const char*> base_type;

protected:
    template <class String>
    explicit constexpr changed(const String& name) :
        base_type(name)
    {}

#ifdef __cpp_rtti
    virtual ~changed() = default;
#endif

public:
    /// Attempt to downcast generic changed event into a specialized one
    /// @remark kind of a weak dynamic_cast, when RTTI isn't available.  Matches
    /// by property name pointer, see traits.h
    template <const char* prop>
    constexpr const changed<prop>* cast_if() const
    {
        if(name != prop)    return nullptr;

#ifdef __cpp_rtti
        return dynamic_cast<const changed<prop>*>(this);
#else
        const changed<prop>* c = static_cast<const changed<prop>*>(this);
        assert(c->invariant());
        return c;
#endif
    }
};

// Take on a pseudo-crtp persona (extra insurance for
// casting safety, doesn't work for RTTI mode though probably)
#ifdef __cpp_rtti
static_assert(sizeof(changed<>) - sizeof(ux::internal::named<const char*>) == sizeof(void*), "");
#else
static_assert(sizeof(changed<>) - sizeof(ux::internal::named<const char*>) == 0, "");
#endif

/// @remark Inherits from generic-case changed<> so that we can pass as
/// a reference in provider::property_changed
template <const char* prop, class Traits>
class changed : public changed<>,
    public internal::changed<Traits, (Traits::has_from > rfc2119::must_not)>
{
    typedef internal::changed<Traits, (Traits::has_from > rfc2119::must_not)> base_type;

public:
    typedef Traits traits;

    template <class ...Args>
    explicit constexpr changed(Args&&...args) :
        changed<>(prop),
        base_type(std::forward<Args>(args)...)
    {}

    explicit constexpr changed(const changed<>& copy_from) :
        changed(cast<prop>(copy_from))
    {}
};

template <const char* prop>
constexpr const changed<prop>& cast(const changed<>& c)
{
    const changed<prop>* result = c.cast_if<prop>();
    assert(result);
    return *result;
}

/// Invoke 'f' with the specialized event only if 'c' is a change of 'prop'
/// @return true if 'f' was invoked
/// @code invoke_if<age>(c, [](const changed<age>& c) {}); @endcode
template <const char* prop, class F>
bool invoke_if(const changed<>& c, F&& f)
{
    const changed<prop>* result = c.cast_if<prop>();

    if(result == nullptr)   return false;

    f(*result);
    return true;
}

}

}}
