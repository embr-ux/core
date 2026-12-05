#pragma once

// Pulls in embr's FEATURE_EMBR_GLOBAL_GC, which itself is driven by
// CONFIG_EMBR_GLOBAL_GC_STORAGE_SZ.  Safe to include on hosts without FreeRTOS.
// Ahead of local includes since the #if below depends on it
#include <embr/platform/freertos/mem/fwd.h>

#if FEATURE_EMBR_GLOBAL_GC
#include "provider.h"

#include <embr/platform/freertos/mem/pool.hpp>

namespace embr::ux::property::freertos {

using global_pool_type = mem::freertos::global_pool_type;

/// provider bound to embr's FreeRTOS global gc pool
using provider = ux::property::provider<global_pool_type, &mem::freertos::global_pool>;

}
#endif
