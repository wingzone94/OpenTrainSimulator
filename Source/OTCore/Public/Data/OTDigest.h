#pragma once
#include "OTCoreExport.h"
#include <string>
#include <string_view>

namespace ot::data {
OTCORE_API std::string sha256Hex(std::string_view data);
}
