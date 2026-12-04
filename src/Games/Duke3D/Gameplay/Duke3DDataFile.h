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
/**
 * @brief Reads a text file from the game folder or a mounted GRP archive.
 *
 * @param imports Engine services that provide access to the file system.
 * @param fileName Name of the text file to read.
 * @param contents Receives the text read from the file.
 * @return true when the file was found and read; otherwise false.
 */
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

/**
 * @brief Reads a complete integer value from a string.
 *
 * The function accepts decimal and base-prefixed values. It leaves value
 * unchanged when the text is not a valid 32-bit integer.
 *
 * @param text Text to convert.
 * @param value Receives the converted integer.
 * @return true when the whole string contains a valid 32-bit integer; otherwise false.
 */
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
