#pragma once

#include "notifier.h"
#include "../context.h"

namespace embr::ux::scheduler::freertos {

template <ESTD_CPP_CONCEPT(concepts::Clock) Clock>
class context : public scheduler::context<Clock>
{

};

}