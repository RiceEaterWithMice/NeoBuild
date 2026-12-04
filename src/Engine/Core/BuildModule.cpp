#include "BuildModule.h"

/*! Sets up .
 *  \param imports imports.
 *  \return True on success, false if something went wrong.
 */
bool BuildModule::Initialize(const BuildEngineImports &imports)
{
    if (initialized_) return true;
    if (imports.version != BuildEngineApiVersion || !imports.engine || !imports.world)
        return false;

    imports_ = &imports;
    initialized_ = true;
    return true;
}

/*! Shuts down .
 */
void BuildModule::Shutdown() noexcept
{
    initialized_ = false;
    imports_ = nullptr;
}

