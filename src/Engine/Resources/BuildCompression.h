#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <vector>

class BUILD_ENGINE_API BuildCompression : public BuildModule
{
public:
    virtual bool Compress(const std::vector<std::uint8_t> &source, std::vector<std::uint8_t> &destination) = 0;
    virtual bool Decompress(const std::vector<std::uint8_t> &source, std::vector<std::uint8_t> &destination) = 0;
};
