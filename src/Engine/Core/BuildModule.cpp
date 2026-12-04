/**
 * @file BuildModule.cpp
 * @brief Provides the common startup and shutdown steps used by engine modules.
 */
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
