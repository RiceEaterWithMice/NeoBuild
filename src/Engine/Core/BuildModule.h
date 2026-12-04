/**
 * @file BuildModule.h
 * @brief Defines the common initialization and shutdown contract for engine services.
 */
#pragma once

#include "BuildExport.h"

#include "BuildEngineAPI.h"

/**
 * @brief Provides the common engine-service initialization and shutdown lifecycle.
 */

class BUILD_ENGINE_API BuildModule
{
public:
    virtual ~BuildModule() = default;

    /**
     * @brief Connects an engine service to the engine imports and prepares it for use.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */

    virtual bool Initialize(const BuildEngineImports &imports);
    /**
     * @brief Releases the resources owned by the engine service.
     */

    virtual void Shutdown() noexcept;

    bool IsInitialized() const noexcept { return initialized_; }

protected:
    const BuildEngineImports *imports_ = nullptr;
    bool initialized_ = false;
};
