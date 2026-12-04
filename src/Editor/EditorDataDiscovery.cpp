/**
 * @file EditorDataDiscovery.cpp
 * @brief Finds folders that contain the game data needed by the editor.
 */
#include "EditorDataDiscovery.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

/**
 * @brief Handles lower for this part of NeoBuild.
 * @param text Text to read or process.
 * @return The lower value.
 */
static std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

/**
 * @brief Handles has loose art for this part of NeoBuild.
 * @param directory Folder to search or use.
 * @return true when the condition is met; otherwise false.
 */
static bool HasLooseArt(const fs::path &directory)
{
    std::error_code ec;
    /**
     * @brief Handles it for this part of NeoBuild.
     * @param directory Folder to search or use.
     * @param skip_permission_denied The skip_permission_denied value used by this operation.
     * @param ec The ec value used by this operation.
     * @return The it value.
     */
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
        if (Lower(it->path().filename().string()) == "tiles000.art") return true;
    return false;
}

// Reads only the GRP directory, never the payload. The format is a 12-byte
// signature, a little-endian entry count, then 16-byte name/size records.
/**
 * @brief Handles group has tiles for this part of NeoBuild.
 * @param archive The archive value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool GroupHasTiles(const fs::path &archive)
{
    /**
     * @brief Handles file for this part of NeoBuild.
     * @param archive The archive value used by this operation.
     * @param binary The binary value used by this operation.
     * @return The file value.
     */
    std::ifstream file(archive, std::ios::binary);
    std::array<std::uint8_t, 16> header{};
    if (!file.read(reinterpret_cast<char *>(header.data()), static_cast<std::streamsize>(header.size()))) return false;
    static constexpr char signature[] = "KenSilverman";
    if (!std::equal(signature, signature + 12, header.begin())) return false;
    const std::uint32_t count = static_cast<std::uint32_t>(header[12]) | (static_cast<std::uint32_t>(header[13]) << 8) |
                                (static_cast<std::uint32_t>(header[14]) << 16) | (static_cast<std::uint32_t>(header[15]) << 24);
    if (count == 0 || count > 65536) return false;
    for (std::uint32_t i = 0; i < count; ++i)
    {
        std::array<char, 16> record{};
        if (!file.read(record.data(), static_cast<std::streamsize>(record.size()))) return false;
        /**
         * @brief Handles name for this part of NeoBuild.
         * @return The name value.
         */
        std::string name(record.data(), 12);
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @return The erase value.
         */
        name.erase(std::find(name.begin(), name.end(), '\0'), name.end());
        if (Lower(name) == "tiles000.art") return true;
    }
    return false;
}

bool EditorDataDiscovery::Inspect(const fs::path &directory, EditorDataCandidate &candidate)
{
    std::error_code ec;
    if (!fs::is_directory(directory, ec)) return false;

    if (HasLooseArt(directory))
    {
        candidate.directory = directory;
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        candidate.archive.clear();
        candidate.label = "loose data files";
        return true;
    }

    /**
     * @brief Handles it for this part of NeoBuild.
     * @param directory Folder to search or use.
     * @param skip_permission_denied The skip_permission_denied value used by this operation.
     * @param ec The ec value used by this operation.
     * @return The it value.
     */
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
    {
        if (Lower(it->path().extension().string()) != ".grp") continue;
        std::error_code fileEc;
        if (!it->is_regular_file(fileEc) || !GroupHasTiles(it->path())) continue;
        candidate.directory = directory;
        candidate.archive = it->path();
        candidate.label = it->path().filename().string();
        return true;
    }
    return false;
}

/**
 * @brief Handles scan directory for this part of NeoBuild.
 * @param directory Folder to search or use.
 * @param depth The depth value used by this operation.
 * @param maxDepth The max depth value used by this operation.
 * @param found The found value used by this operation.
 * @param seen The seen value used by this operation.
 */
static void ScanDirectory(const fs::path &directory, std::size_t depth, std::size_t maxDepth,
                          std::vector<EditorDataCandidate> &found, std::vector<fs::path> &seen)
{
    std::error_code ec;
    const fs::path canonical = fs::weakly_canonical(directory, ec);
    if (ec) return;
    if (std::find(seen.begin(), seen.end(), canonical) != seen.end()) return;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param canonical The canonical value used by this operation.
     * @return The push_back value.
     */
    seen.push_back(canonical);

    EditorDataCandidate candidate;
    if (EditorDataDiscovery::Inspect(directory, candidate)) found.push_back(candidate);
    if (depth >= maxDepth) return;

    // Bounded so scanning a crowded folder such as a home directory stays quick.
    constexpr std::size_t MaxChildren = 256;
    std::size_t visited = 0;
    /**
     * @brief Handles it for this part of NeoBuild.
     * @param directory Folder to search or use.
     * @param skip_permission_denied The skip_permission_denied value used by this operation.
     * @param ec The ec value used by this operation.
     * @return The it value.
     */
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end && visited < MaxChildren; it.increment(ec))
    {
        std::error_code typeEc;
        if (!it->is_directory(typeEc) || it->is_symlink(typeEc)) continue;
        ++visited;
        /**
         * @brief Handles scan directory for this part of NeoBuild.
         * @param seen The seen value used by this operation.
         * @return The scan directory value.
         */
        ScanDirectory(it->path(), depth + 1, maxDepth, found, seen);
    }
}

std::vector<EditorDataCandidate> EditorDataDiscovery::Scan(const std::vector<fs::path> &roots, std::size_t maxDepth)
{
    std::vector<EditorDataCandidate> found;
    std::vector<fs::path> seen;
    for (const fs::path &root : roots)
    {
        std::error_code ec;
        if (!root.empty() && fs::is_directory(root, ec)) ScanDirectory(root, 0, maxDepth, found, seen);
    }
    return found;
}

std::vector<fs::path> EditorDataDiscovery::DefaultRoots(const fs::path &executable)
{
    std::vector<fs::path> roots;
    std::error_code ec;
    if (const char *configured = std::getenv("BUILD_GAME_DIR"); configured && *configured)
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        roots.push_back(fs::u8path(configured));
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    roots.push_back(fs::current_path(ec));
    const fs::path exeDirectory = fs::absolute(executable, ec).parent_path();
    if (!exeDirectory.empty())
    {
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param exeDirectory The exe directory value used by this operation.
         * @return The push_back value.
         */
        roots.push_back(exeDirectory);
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        roots.push_back(exeDirectory / "Data");
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        roots.push_back(exeDirectory.parent_path() / "Data");
    }

    const auto addFromEnvironment = [&roots](const char *variable, const char *suffix)
    {
        if (const char *value = std::getenv(variable); value && *value)
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param suffix The suffix value used by this operation.
             * @return The push_back value.
             */
            roots.push_back(fs::u8path(value) / suffix);
    };
    /**
     * @brief Handles add from environment for this part of NeoBuild.
     * @return The add from environment value.
     */
    addFromEnvironment("HOME", ".steam/steam/steamapps/common");
    /**
     * @brief Handles add from environment for this part of NeoBuild.
     * @return The add from environment value.
     */
    addFromEnvironment("HOME", ".local/share/Steam/steamapps/common");
    /**
     * @brief Handles add from environment for this part of NeoBuild.
     * @return The add from environment value.
     */
    addFromEnvironment("HOME", "Library/Application Support/Steam/steamapps/common");
    /**
     * @brief Handles add from environment for this part of NeoBuild.
     * @return The add from environment value.
     */
    addFromEnvironment("ProgramFiles(x86)", "Steam/steamapps/common");
    /**
     * @brief Handles add from environment for this part of NeoBuild.
     * @return The add from environment value.
     */
    addFromEnvironment("ProgramFiles", "Steam/steamapps/common");
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    roots.push_back("C:/GOG Games");
    return roots;
}

bool EditorDataDiscovery::LoadChoice(const fs::path &file, fs::path &directory)
{
    /**
     * @brief Handles stream for this part of NeoBuild.
     * @param file The file value used by this operation.
     * @return The stream value.
     */
    std::ifstream stream(file);
    std::string line;
    if (!stream || !std::getline(stream, line)) return false;
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
    if (line.empty()) return false;
    directory = fs::u8path(line);
    return true;
}

bool EditorDataDiscovery::SaveChoice(const fs::path &file, const fs::path &directory)
{
    std::error_code ec;
    if (file.has_parent_path()) fs::create_directories(file.parent_path(), ec);
    /**
     * @brief Handles stream for this part of NeoBuild.
     * @param file The file value used by this operation.
     * @param trunc The trunc value used by this operation.
     * @return The stream value.
     */
    std::ofstream stream(file, std::ios::trunc);
    if (!stream) return false;
    /**
     * @brief Handles u8string for this part of NeoBuild.
     * @return The u8string value.
     */
    stream << directory.u8string() << '\n';
    return static_cast<bool>(stream);
}
