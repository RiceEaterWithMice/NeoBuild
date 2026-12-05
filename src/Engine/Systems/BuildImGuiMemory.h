#pragma once

#include "../Core/BuildExport.h"

#include <cstddef>

BUILD_ENGINE_API void *BuildImGuiAllocate(std::size_t size, void *userData);
BUILD_ENGINE_API void BuildImGuiFree(void *memory, void *userData);
