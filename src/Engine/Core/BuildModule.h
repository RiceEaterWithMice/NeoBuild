/**
 * @file BuildModule.h
 * @brief Defines the common startup and shutdown steps used by engine modules.
 */
#pragma once

#include "BuildExport.h"

#include "BuildEngineAPI.h"

/**
 * @brief Defines the common startup and shutdown steps used by engine modules.
 */
class BUILD_ENGINE_API BuildModule
{
public:
    /**
     * @brief Releases the resources owned by this object.
     */
    virtual ~BuildModule() = default;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Initialize(const BuildEngineImports &imports);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    virtual void Shutdown() noexcept;

    /**
     * @brief Checks whether initialized is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsInitialized() const noexcept { return initialized_; }

protected:
    const BuildEngineImports *imports_ = nullptr;
    bool initialized_ = false;
};
