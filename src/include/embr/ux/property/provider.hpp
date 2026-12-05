#pragma once

#include "provider.h"

namespace embr::ux::property {

template <const char* prop, class Verify>
template <class Provider, class T>
void property<prop, Verify>::set(Provider* pp, T&& value)
{
    pp->template update<prop>(value_, std::forward<T>(value));
}

}
