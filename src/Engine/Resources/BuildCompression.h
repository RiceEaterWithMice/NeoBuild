/**
 * @file BuildCompression.h
 * @brief Defines the compression operations used by BUILD resource files.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstdint>
#include <vector>

/**
 * @brief Defines the compression operations used by BUILD resource files.
 */
class BUILD_ENGINE_API BuildCompression : public BuildModule
{
public:
    /**
     * @brief Handles compress for this object.
     * @param source Source path or data used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Compress(const std::vector<std::uint8_t> &source, std::vector<std::uint8_t> &destination) = 0;
    /**
     * @brief Handles decompress for this object.
     * @param source Source path or data used by this operation.
     * @param destination Destination path for the output file.
     * @return true when the operation succeeds; otherwise false.
     */
    virtual bool Decompress(const std::vector<std::uint8_t> &source, std::vector<std::uint8_t> &destination) = 0;
};
