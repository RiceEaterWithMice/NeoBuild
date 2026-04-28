#include "BuildModule.h"

bool BuildModule::Initialize(const BuildEngineImports &imports)
{
    if (initialized_) return true;
    if (imports.version != BuildEngineApiVersion || !imports.engine || !imports.world)
        return false;

    imports_ = &imports;
    initialized_ = true;
    return true;
}

void BuildModule::Shutdown() noexcept
{
    initialized_ = false;
    imports_ = nullptr;
}
