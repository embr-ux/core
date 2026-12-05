#pragma once

#include <estd/type_traits.h>
#include <utility>

// DEBT: concepts.h up front, since lock-handle.h (via unique-handle.h) needs
// mem concepts visible when ESTD_CPP_CONCEPT is active (c++20 and up)
#include <embr/mem/v1/concepts.h>
#include <embr/mem/v1/unique-handle.h>
#include <embr/mem/v1/functional/list.h>

#include "changed.h"
#include "property.h"

namespace embr { namespace ux { namespace property {

namespace internal {

// Choose between a 'to' only or a 'from' and 'to' changed event, depending on
// what traits support
template <const char* prop, bool has_from>
struct changed_factory;

template <const char* prop>
struct changed_factory<prop, true>
{
    template <class From, class To>
    static ux::property::changed<prop> make(const From& from, const To& to)
    {
        return ux::property::changed<prop>(from, to);
    }
};

template <const char* prop>
struct changed_factory<prop, false>
{
    template <class From, class To>
    static ux::property::changed<prop> make(const From&, const To& to)
    {
        return ux::property::changed<prop>(to);
    }
};

}

/// Class which hosts 'property_changed' event, which itself is agnostic to
/// which particular property is changing
template <class Pool, Pool* pool>
class provider
{
    template <const char* prop, class Verify>
    friend class property;

    typedef mem::v1::funclist<void(const ux::property::changed<>&), Pool, pool> funclist_type;

protected:
    /// Assign and emit changed signal only on change, routing through 'property',
    /// then finally 'update'
    template <const char* prop, class New>
    void set(property<prop>& dest, New&& value)
    {
        dest.set(this, std::forward<New>(value));
    }

    /// Emit changed signal without any assignment nor any knowledge of a
    /// 'from'.
    /// @remark Past tense as opposed to present tense of the others to emphasize
    /// external party already set/updated the variable in question and we are
    /// merely notifying of the occurrence
    template <const char* prop, class New>
    void changed(New&& value)
    {
        ux::property::changed<prop> c(std::forward<New>(value));

        property_changed.invoke(c);
    }

    /// Assign and emit changed signal always, regardless of change
    template <const char* prop, class Dest, class New>
    void set(Dest& dest, New&& value)
    {
        typedef typename props::traits<prop>::type value_type;

        static_assert(estd::is_convertible<Dest, value_type>::value &&
            estd::is_convertible<New, value_type>::value,
            "Dest and New must convert to the property type");

        // DEBT: Can't yet be const since 'invoke' call below itself
        // isn't const yet
        ux::property::changed<prop> c = internal::changed_factory<
            prop,
            (props::traits<prop>::has_from > rfc2119::must_not)>::make(dest, value);

        // 'value' is deliberately not forwarded until here, since 'c' needs its own copy
        dest = std::forward<New>(value);

        property_changed.invoke(c);
    }

    /// Assign and emit changed signal only on change
    template <const char* prop, class Dest, class New>
    void update(Dest& dest, New&& value)
    {
        if(dest == value)   return;

        set<prop>(dest, std::forward<New>(value));
    }

public:
    typedef typename funclist_type::value_type handle_type;

    // DEBT: Open-ended initializer like this not great, in_place_t and similar may be
    // interesting
    /// @param args passed through to funclist, which expects the Pool* when
    ///     'pool' template parameter is nullptr
    template <class ...Args>
    constexpr provider(Args&&...args) : property_changed(std::forward<Args>(args)...) {}

    /// Funclist of handlers: push_back/+= to add, erase/-= to remove
    funclist_type property_changed;
};

}}}
