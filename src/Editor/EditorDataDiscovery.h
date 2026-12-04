/**
 * @file EditorDataDiscovery.h
 * @brief Handles editor data discovery as part of the map editor.
 */
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

// A folder the editor can load game data from: either loose TILES000.ART,
// PALETTE.DAT and TABLES.DAT files, or a GRP archive that contains them.
/**
 * @brief Stores the editor data candidate data used by this part of NeoBuild.
 */
struct EditorDataCandidate
{
    std::filesystem::path directory;
    // Empty when the files are loose in the directory.
    std::filesystem::path archive;
    // Short description for the selection prompt, for example "DUKE3D.GRP".
    std::string label;
};

namespace EditorDataDiscovery
{
// Returns true when the directory holds usable data. Names are matched
// case-insensitively because original data ships in upper case.
bool Inspect(const std::filesystem::path &directory, EditorDataCandidate &candidate);

// Looks at each root and its subfolders down to maxDepth levels. Duplicate
// folders are reported once. The result is ordered by the roots' order.
std::vector<EditorDataCandidate> Scan(const std::vector<std::filesystem::path> &roots,
                                      std::size_t maxDepth = 2);

// Folders worth scanning on this machine: the working directory, the folders
// next to the executable, BUILD_GAME_DIR and well-known game install paths.
std::vector<std::filesystem::path> DefaultRoots(const std::filesystem::path &executable);

// A previously chosen folder is stored as one line of UTF-8 text.
bool LoadChoice(const std::filesystem::path &file, std::filesystem::path &directory);
bool SaveChoice(const std::filesystem::path &file, const std::filesystem::path &directory);
}
