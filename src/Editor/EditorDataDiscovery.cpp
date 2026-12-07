#include "EditorDataDiscovery.h"
#include "../Engine/Platform/BuildPlatform.h"
#include "../Engine/Platform/BuildPath.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <system_error>

namespace fs = std::filesystem;

static std::string Lower(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return text;
}

static bool HasLooseArt(const fs::path &directory)
{
    std::error_code ec;
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end; it.increment(ec))
        if (Lower(it->path().filename().string()) == "tiles000.art") return true;
    return false;
}

// Reads only the GRP directory, never the payload. The format is a 12-byte
// signature, a little-endian entry count, then 16-byte name/size records.
static bool GroupHasTiles(const fs::path &archive)
{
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
        std::string name(record.data(), 12);
        name.erase(std::find(name.begin(), name.end(), '\0'), name.end());
        if (Lower(name) == "tiles000.art") return true;
    }
    return false;
}

bool EditorDataDiscovery::Inspect(const fs::path &directory, EditorDataCandidate &candidate)
{
    std::error_code ec;
    const fs::path projectDirectory = fs::absolute(directory, ec).lexically_normal();
    if (ec || !fs::is_directory(projectDirectory, ec)) return false;

    const std::array<fs::path, 2> dataDirectories = {
        projectDirectory, projectDirectory / "Data"
    };
    for (const fs::path &dataDirectory : dataDirectories)
    {
        std::error_code dataError;
        if (!fs::is_directory(dataDirectory, dataError)) continue;

        if (HasLooseArt(dataDirectory))
        {
            candidate.directory = projectDirectory;
            candidate.dataDirectory = dataDirectory;
            candidate.archive.clear();
            candidate.label = dataDirectory == directory ? "loose data files" : "Data (loose files)";
            return true;
        }

        fs::directory_iterator it(dataDirectory, fs::directory_options::skip_permission_denied, dataError);
        for (const fs::directory_iterator end; !dataError && it != end; it.increment(dataError))
        {
            if (Lower(it->path().extension().string()) != ".grp") continue;
            std::error_code fileEc;
            if (!it->is_regular_file(fileEc) || !GroupHasTiles(it->path())) continue;
            candidate.directory = directory;
            candidate.dataDirectory = dataDirectory;
            candidate.archive = it->path();
            candidate.label = it->path().filename().string();
            return true;
        }
    }
    return false;
}

static void ScanDirectory(const fs::path &directory, std::size_t depth, std::size_t maxDepth,
                          std::vector<EditorDataCandidate> &found, std::vector<fs::path> &seen)
{
    std::error_code ec;
    const fs::path canonical = fs::weakly_canonical(directory, ec);
    if (ec) return;
    if (std::find(seen.begin(), seen.end(), canonical) != seen.end()) return;
    seen.push_back(canonical);

    EditorDataCandidate candidate;
    const bool foundProject = EditorDataDiscovery::Inspect(directory, candidate);
    if (foundProject) found.push_back(candidate);
    if (depth >= maxDepth) return;

    // Bounded so scanning a crowded folder such as a home directory stays quick.
    constexpr std::size_t MaxChildren = 256;
    std::size_t visited = 0;
    fs::directory_iterator it(directory, fs::directory_options::skip_permission_denied, ec);
    for (const fs::directory_iterator end; !ec && it != end && visited < MaxChildren; it.increment(ec))
    {
        std::error_code typeEc;
        if (!it->is_directory(typeEc) || it->is_symlink(typeEc)) continue;
        if (foundProject && it->path().lexically_normal() ==
            candidate.dataDirectory.lexically_normal()) continue;
        ++visited;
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
        const fs::path absoluteRoot = fs::absolute(root, ec).lexically_normal();
        if (!ec && !root.empty() && fs::is_directory(absoluteRoot, ec))
            ScanDirectory(absoluteRoot, 0, maxDepth, found, seen);
    }
    return found;
}

std::vector<fs::path> EditorDataDiscovery::DefaultRoots(const fs::path &executable)
{
    std::vector<fs::path> roots;
    std::error_code ec;
    const std::string configured = BuildPlatform::GetEnvironmentVariable("BUILD_GAME_DIR");
    if (!configured.empty()) roots.push_back(BuildPathFromUtf8(configured));
    roots.push_back(fs::current_path(ec));
    const fs::path exeDirectory = fs::absolute(executable, ec).parent_path();
    if (!exeDirectory.empty())
    {
        roots.push_back(exeDirectory);
        roots.push_back(exeDirectory / "Data");
        roots.push_back(exeDirectory.parent_path() / "Data");
    }

    const auto addFromEnvironment = [&roots](const char *variable, const char *suffix)
    {
        const std::string value = BuildPlatform::GetEnvironmentVariable(variable);
        if (!value.empty()) roots.push_back(BuildPathFromUtf8(value) / suffix);
    };
    addFromEnvironment("HOME", ".steam/steam/steamapps/common");
    addFromEnvironment("HOME", ".local/share/Steam/steamapps/common");
    addFromEnvironment("HOME", "Library/Application Support/Steam/steamapps/common");
    addFromEnvironment("ProgramFiles(x86)", "Steam/steamapps/common");
    addFromEnvironment("ProgramFiles", "Steam/steamapps/common");
    roots.push_back("C:/GOG Games");
    return roots;
}

bool EditorDataDiscovery::LoadChoice(const fs::path &file, fs::path &directory)
{
    std::ifstream stream(file);
    std::string line;
    if (!stream || !std::getline(stream, line)) return false;
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n' || line.back() == ' ')) line.pop_back();
    if (line.empty()) return false;
    directory = BuildPathFromUtf8(line);
    return true;
}

bool EditorDataDiscovery::SaveChoice(const fs::path &file, const fs::path &directory)
{
    std::error_code ec;
    if (file.has_parent_path()) fs::create_directories(file.parent_path(), ec);
    std::ofstream stream(file, std::ios::trunc);
    if (!stream) return false;
    stream << BuildPathToUtf8(directory) << '\n';
    return static_cast<bool>(stream);
}
