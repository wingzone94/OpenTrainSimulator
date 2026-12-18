#pragma once

// UBT maps OTCORE_API to DLLEXPORT or DLLIMPORT via the platform header.
#if defined(OTCORE_UE_MODULE)
#include "HAL/Platform.h"
#else
#define OTCORE_API
#endif
