/**
 * @file EditorDataDiscovery.h
 * @brief Defines the editor's game-data search and saved-folder selection functions.
 */
#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

// A folder the editor can load game data from: either loose TILES000.ART,
// PALETTE.DAT and TABLES.DAT files, or a GRP archive that contains them.
/**
 * @brief Stores a discovered game data folder and which required resource files were found.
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
/**
 * @brief Checks whether a folder contains the resource files needed to edit its maps.
 *
 * File names are matched without regard to letter case because the original
 * game files are usually stored in upper case.
 *
 * @param directory Folder to inspect.
 * @param candidate Receives the folder details when the required files are found.
 * @return true when the folder contains usable game data; otherwise false.
 */

bool Inspect(const std::filesystem::path &directory, EditorDataCandidate &candidate);

/**
 * @brief Searches the supplied folders and their subfolders for usable game data.
 *
 * The search checks each root and its subfolders down to maxDepth levels.
 * Duplicate folders are returned only once, in the same order as the roots.
 *
 * @param roots Folders where the search should begin.
 * @param maxDepth Maximum number of subfolder levels to visit.
 * @return The game data folders found by the search.
 */

std::vector<EditorDataCandidate> Scan(const std::vector<std::filesystem::path> &roots,
                                      std::size_t maxDepth = 2);

/**
 * @brief Returns the working, executable, environment and common install folders to search.
 *
 * @param executable Path to the editor executable.
 * @return Folders worth checking for game data.
 */

std::vector<std::filesystem::path> DefaultRoots(const std::filesystem::path &executable);

/**
 * @brief Reads the game data folder selected during the previous editor session.
 *
 * The saved choice is stored as one line of UTF-8 text.
 *
 * @param file File used to store the selected folder.
 * @param directory Receives the folder saved in the file.
 * @return true when a saved folder could be read; otherwise false.
 */

bool LoadChoice(const std::filesystem::path &file, std::filesystem::path &directory);
/**
 * @brief Stores the selected game data folder for the next editor session.
 *
 * @param file File used to store the selected folder.
 * @param directory Folder selected by the user.
 * @return true when the choice was saved; otherwise false.
 */

bool SaveChoice(const std::filesystem::path &file, const std::filesystem::path &directory);
}
