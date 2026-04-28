#pragma once

#include "BuildExport.h"

#include "BuildEngineAPI.h"

class BUILD_ENGINE_API BuildModule
{
public:
    virtual ~BuildModule() = default;

    virtual bool Initialize(const BuildEngineImports &imports);
    virtual void Shutdown() noexcept;

    bool IsInitialized() const noexcept { return initialized_; }

protected:
    const BuildEngineImports *imports_ = nullptr;
    bool initialized_ = false;
};
