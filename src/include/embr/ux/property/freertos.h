#pragma once

// Pulls in embr's FEATURE_EMBR_GLOBAL_GC, which itself is driven by
// CONFIG_EMBR_GLOBAL_GC_STORAGE_SZ.  Safe to include on hosts without FreeRTOS
#include <embr/platform/freertos/mem/fwd.h>

#if FEATURE_EMBR_GLOBAL_GC
#include "provider.h"

#include <embr/platform/freertos/mem/pool.hpp>

namespace embr { namespace ux { namespace property { namespace freertos {

typedef mem::freertos::global_pool_type global_pool_type;

/// provider bound to embr's FreeRTOS global gc pool
typedef ux::property::provider<global_pool_type, &mem::freertos::global_pool> provider;

}}}}
#endif
