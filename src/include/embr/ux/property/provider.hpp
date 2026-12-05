#pragma once

#include "provider.h"

namespace embr { namespace ux { namespace property {

template <const char* prop, class Verify>
template <class Provider, class T>
void property<prop, Verify>::set(Provider* pp, T&& value)
{
    pp->template update<prop>(value_, std::forward<T>(value));
}

}}}
