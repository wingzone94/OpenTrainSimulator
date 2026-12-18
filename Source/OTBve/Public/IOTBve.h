#pragma once
#include "Modules/ModuleInterface.h"
#include "OTBveTypes.h"

class IOTBve : public IModuleInterface {
public:
    virtual ot::bve::ImportResult Import(const ot::bve::ImportRequest& Request) = 0;
};
