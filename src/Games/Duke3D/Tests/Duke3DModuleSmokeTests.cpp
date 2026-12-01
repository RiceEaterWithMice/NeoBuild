#include <Core/BuildEngine.h>
#include <Runtime/BuildApplication.h>

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace
{
void AppendU16(std::vector<std::uint8_t> &bytes, std::uint16_t value)
{
    bytes.push_back(static_cast<std::uint8_t>(value));
    bytes.push_back(static_cast<std::uint8_t>(value >> 8));
}

void AppendU32(std::vector<std::uint8_t> &bytes, std::uint32_t value)
{
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(value >> shift));
}

bool WriteArtFixture(const std::filesystem::path &path)
{
    std::vector<std::uint8_t> bytes;
    AppendU32(bytes, 1);
    AppendU32(bytes, 1);
    AppendU32(bytes, 0);
    AppendU32(bytes, 0);
    AppendU16(bytes, 2);
    AppendU16(bytes, 2);
    AppendU32(bytes, 0);
    bytes.insert(bytes.end(), { 1, 2, 3, 4 });

    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file.write(reinterpret_cast<const char *>(bytes.data()),
                static_cast<std::streamsize>(bytes.size()));
    return file.good();
}

bool WriteMapFixture(const std::filesystem::path &directory)
{
    BuildEngine engine;
    if (!engine.ConfigureRenderer(nullptr) || !engine.Initialize()) return false;

    engine.GetExports().platform->SetGameContentDirectory(directory);
    BuildWorld &world = engine.GetWorld();
    BuildSector sector;
    sector.firstWall = 0;
    sector.wallCount = 4;
    sector.ceilingZ = -4096;
    sector.floorZ = 4096;
    sector.ceilingTexture = 0;
    sector.floorTexture = 0;
    world.sectors = { sector };
    world.walls = {
        BuildWall{ 0, 0, 1 },
        BuildWall{ 4096, 0, 2 },
        BuildWall{ 4096, 4096, 3 },
        BuildWall{ 0, 4096, 0 }
    };
    world.camera.position = { 2048.0, 2048.0, 0.0 };
    world.camera.angle = 0;
    world.camera.horizon = 100;
    world.camera.sector = 0;

    const bool saved = engine.GetExports().maps->Save("E1L1.MAP");
    engine.Shutdown();
    return saved;
}

bool WriteManifest(const std::filesystem::path &path,
                   const std::filesystem::path &modulePath,
                   const std::string &contentDirectory)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) return false;
    file << "{\n"
         << "  \"id\": \"duke3d-smoke\",\n"
         << "  \"name\": \"Duke3D Module Smoke Test\",\n"
         << "  \"version\": \"test\",\n"
         << "  \"apiVersion\": 4,\n"
         << "  \"module\": \"" << modulePath.filename().string() << "\",\n"
         << "  \"contentDirectory\": \"" << contentDirectory << "\"\n"
         << "}\n";
    return file.good();
}
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: duke3d_module_smoke_tests <Duke3DGame-module>\n";
        return 2;
    }

    const std::filesystem::path modulePath = std::filesystem::absolute(argv[1]);
    std::error_code error;
    if (!std::filesystem::is_regular_file(modulePath, error) || error)
    {
        std::cerr << "Duke3D game module does not exist: " << modulePath.string() << '\n';
        return 2;
    }

    const std::string suffix = std::to_string(
        std::chrono::steady_clock::now().time_since_epoch().count());
    const std::string contentDirectory = "DataSmoke-" + suffix;
    const std::filesystem::path contentPath = modulePath.parent_path() / contentDirectory;
    const std::filesystem::path manifestPath =
        modulePath.parent_path() / ("duke3d-smoke-" + suffix + ".json");

    std::filesystem::create_directories(contentPath, error);
    if (error || !WriteArtFixture(contentPath / "TILES000.ART") ||
        !WriteMapFixture(contentPath) ||
        !WriteManifest(manifestPath, modulePath, contentDirectory))
    {
        std::cerr << "Could not create the synthetic Duke3D content fixture\n";
        std::filesystem::remove_all(contentPath, error);
        std::filesystem::remove(manifestPath, error);
        return 3;
    }

    BuildApplicationOptions options;
    options.gameModule = manifestPath;
    options.window.headless = true;
    options.enableAudio = false;
    options.maximumFrames = 4;
    options.fixedUpdateSeconds = 1.0 / 60.0;

    BuildApplication application;
    std::string runError;
    const bool succeeded = application.Run(options, &runError);
    std::filesystem::remove_all(contentPath, error);
    std::filesystem::remove(manifestPath, error);

    if (!succeeded)
    {
        std::cerr << "Duke3D module smoke test failed: " << runError << '\n';
        return 4;
    }

    std::cout << "Duke3D module loaded, ran four headless frames and shut down cleanly\n";
    return 0;
}
