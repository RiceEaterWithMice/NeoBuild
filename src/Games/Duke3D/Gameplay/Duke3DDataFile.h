/**
 * @file Duke3DDataFile.h
 * @brief Defines the data read from the Duke3D game files.
 */
#pragma once

#include <Resources/BuildFileSystem.h>
#include <SDK/BuildGame.h>

#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

// Game definitions are optional text files. They may be loose files beside the
// game data or entries inside the mounted group archive.
inline bool Duke3DReadTextFile(const BuildGameImports &imports,
                               const char *fileName,
                               std::string &contents)
{
    if (!imports.fileSystem || !fileName) return false;

    std::vector<std::uint8_t> bytes;
    if (!imports.fileSystem->ReadFile(fileName, bytes) &&
        !imports.fileSystem->ReadGroupEntry(fileName, bytes))
        return false;

    contents.assign(bytes.begin(), bytes.end());
    return true;
}

inline bool Duke3DParseInteger(const std::string &text, std::int32_t &value)
{
    try
    {
        std::size_t used = 0;
        const long parsed = std::stol(text, &used, 0);
        if (used != text.size() || parsed < INT32_MIN || parsed > INT32_MAX)
            return false;
        value = static_cast<std::int32_t>(parsed);
        return true;
    } catch (...)
    {
        return false;
    }
}
