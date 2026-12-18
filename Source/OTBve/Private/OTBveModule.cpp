#include "IOTBve.h"
#include "Modules/ModuleManager.h"
#include "OTBveImporter.h"

class FOTBveModule final : public IOTBve {
    ot::bve::ImportResult Import(const ot::bve::ImportRequest& Request) override {
        return ot::bve::importBveScenario(Request);
    }
};
IMPLEMENT_MODULE(FOTBveModule, OTBve)
