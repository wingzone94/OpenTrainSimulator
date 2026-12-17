#pragma once

#include "OTBveTypes.h"

namespace ot::bve {

// Import a local BVE 5/6 scenario directory into an isolated OTCore candidate bundle.
// Never executes external DLLs/binaries, never reads outside rootDirectoryPath,
// and never modifies standard packs.
ImportResult importBveScenario(const ImportRequest& request);

} // namespace ot::bve
