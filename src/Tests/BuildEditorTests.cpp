#include "EditorDocument.h"
#include "EditorUi.h"
#include "../Engine/Assets/BuildArtManager.h"
#include "../Engine/Geometry/BuildGeometry.h"
#include "../Engine/Systems/BuildDebugOverlay.h"
#include "../Engine/Platform/BuildPath.h"

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_null.h>

#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

static std::vector<EditorPoint> Square(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1, bool clockwise)
{
    std::vector<EditorPoint> points{{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    if (!clockwise) std::reverse(points.begin(), points.end());
    return points;
}

static void ExpectSound(const EditorDocument &doc)
{
    const std::vector<std::string> problems = doc.Validate();
    for (const std::string &problem : problems) std::cerr << "problem: " << problem << '\n';
    assert(problems.empty());
}

static void TestUtf8PathConversions()
{
    const std::u8string encodedPath = u8"NeoBuild/\u65E5\u672C\u8A9E/\u00E9.map";
    std::string utf8Path;
    utf8Path.reserve(encodedPath.size());
    for (const char8_t value : encodedPath)
        utf8Path.push_back(static_cast<char>(value));

    const fs::path path = BuildPathFromUtf8(utf8Path);
    assert(!path.empty());
    assert(BuildPathToUtf8(path) == utf8Path);
}

static std::int64_t Area2(const BuildWorld &world, std::size_t sector)
{
    const BuildSector &s = world.sectors[sector];
    std::int64_t area = 0;
    for (std::uint32_t i = 0; i < s.wallCount; ++i)
    {
        const BuildWall &a = world.walls[s.firstWall + i];
        const BuildWall &b = world.walls[a.point2];
        area += static_cast<std::int64_t>(a.x) * b.y - static_cast<std::int64_t>(b.x) * a.y;
    }
    return area;
}

static void TestSnap()
{
    assert(EditorDocument::Snap(0, 64) == 0);
    assert(EditorDocument::Snap(31, 64) == 0);
    assert(EditorDocument::Snap(32, 64) == 64);
    assert(EditorDocument::Snap(-31, 64) == 0);
    assert(EditorDocument::Snap(-33, 64) == -64);
    assert(EditorDocument::Snap(-96, 64) == -64 || EditorDocument::Snap(-96, 64) == -128);
    assert(EditorDocument::Snap(37, 1) == 37);
    assert(EditorDocument::Snap(37, 0) == 37);
}

static void TestAddSector()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    std::string error;

    // Either input winding produces the same stored winding.
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 1, 2, 3, &error) == 0);
    assert(doc.AddSector(Square(2048, 0, 3072, 1024, false), -8192, 8192, 1, 2, 3, &error) == 1);
    assert(Area2(doc.World(), 0) > 0);
    assert(Area2(doc.World(), 1) > 0);
    assert(doc.World().sectors[0].ceilingTexture == 1);
    assert(doc.World().sectors[0].floorTexture == 2);
    assert(doc.World().walls[0].texture == 3);
    ExpectSound(doc);

    // Failures leave the map untouched.
    const std::size_t walls = doc.World().walls.size();
    assert(doc.AddSector({{0, 0}, {10, 10}}, -8192, 8192, 0, 0, 0, &error) < 0);
    assert(doc.AddSector({{0, 0}, {10, 0}, {20, 0}}, -8192, 8192, 0, 0, 0, &error) < 0);
    assert(error.find("area") != std::string::npos);
    assert(doc.AddSector({{0, 0}, {100, 100}, {100, 0}, {0, 50}}, -8192, 8192, 0, 0, 0, &error) < 0);
    assert(error.find("crosses") != std::string::npos);
    assert(doc.AddSector(Square(5000, 0, 6000, 1000, true), 8192, -8192, 0, 0, 0, &error) < 0);
    assert(doc.World().walls.size() == walls);
    assert(doc.World().sectors.size() == 2);

    // Repeated points are collapsed.
    assert(doc.AddSector({{0, 4096}, {0, 4096}, {512, 4096}, {512, 5000}, {0, 5000}, {0, 4096}}, -8192, 8192, 0, 0, 0, &error) == 2);
    assert(doc.World().sectors[2].wallCount == 4);
    ExpectSound(doc);
}

static void TestLinkingAndSplit()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);

    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    // Shares the x == 1024 edge with the first sector.
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);

    int portals = 0;
    for (const BuildWall &wall : doc.World().walls) portals += wall.nextWall >= 0 ? 1 : 0;
    assert(portals == 2);
    ExpectSound(doc);

    // Find the shared wall of sector 0 and split it.
    std::int32_t shared = -1;
    const BuildSector &first = doc.World().sectors[0];
    for (std::uint32_t i = 0; i < first.wallCount; ++i)
        if (doc.World().walls[first.firstWall + i].nextWall >= 0) shared = static_cast<std::int32_t>(first.firstWall + i);
    assert(shared >= 0);

    const std::size_t wallsBefore = doc.World().walls.size();
    assert(doc.SplitWall(shared, 1024, 512) >= 0);
    assert(doc.World().walls.size() == wallsBefore + 2);
    assert(doc.World().sectors[0].wallCount == 5);
    assert(doc.World().sectors[1].wallCount == 5);
    ExpectSound(doc);

    // Splitting at an existing vertex is refused.
    assert(doc.SplitWall(0, doc.World().walls[0].x, doc.World().walls[0].y) < 0);

    // Moving the shared vertex moves it in both sectors.
    const std::int32_t vertex = doc.PickVertex(1024, 512, 4.0);
    assert(vertex >= 0);
    assert(doc.MoveVertex(vertex, 1100, 512));
    int moved = 0;
    for (const BuildWall &wall : doc.World().walls) moved += (wall.x == 1100 && wall.y == 512) ? 1 : 0;
    assert(moved == 2);
    ExpectSound(doc);

    // Picking.
    assert(doc.PickVertex(5000, 5000, 10.0) < 0);
    assert(doc.PickWall(512, 2, 10.0) >= 0);
    assert(doc.PickSector(512, 512) == 0);
    assert(doc.PickSector(1500, 512) == 1);
    assert(doc.PickSector(-500, 512) < 0);
    assert(doc.SectorOfWall(static_cast<std::int32_t>(doc.World().walls.size()) - 1) == 1);
}

static void TestDeleteSector()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);

    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    assert(doc.AddSector(Square(2048, 0, 3072, 1024, true), -8192, 8192, 0, 0, 0) == 2);
    assert(doc.AddSprite(1500, 500, 7) >= 0);
    assert(doc.AddSprite(2500, 500, 8) >= 0);
    assert(doc.AddSprite(100, 100, 9) >= 0);
    assert(doc.World().sprites[1].sector == 2);
    ExpectSound(doc);

    // Remove the middle sector: its sprite goes, neighbours become solid.
    assert(doc.DeleteSector(1));
    assert(doc.World().sectors.size() == 2);
    assert(doc.World().walls.size() == 8);
    assert(doc.World().sprites.size() == 2);
    for (const BuildWall &wall : doc.World().walls) assert(wall.nextWall < 0 && wall.nextSector < 0);
    assert(doc.World().sprites[0].texture == 8 && doc.World().sprites[0].sector == 1);
    assert(doc.World().sprites[1].texture == 9 && doc.World().sprites[1].sector == 0);
    doc.SetPlayerStart(100, 100, 512);
    assert(doc.World().camera.sector == 0);
    ExpectSound(doc);

    // Remove the first; the remaining indices shift down.
    assert(doc.DeleteSector(0));
    assert(doc.World().sectors.size() == 1);
    assert(doc.World().sectors[0].firstWall == 0);
    assert(doc.World().camera.sector == -1);
    doc.SetPlayerStart(2500, 500, 0);
    ExpectSound(doc);

    assert(!doc.DeleteSector(5));
    assert(!doc.DeleteSector(-1));
    assert(doc.DeleteSector(0));
    assert(doc.World().walls.empty() && doc.World().sectors.empty());
}

static void TestSprites()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);

    assert(doc.AddSprite(5000, 5000, 1) < 0); // outside every sector
    const std::int32_t sprite = doc.AddSprite(512, 512, 1);
    assert(sprite == 0);
    assert(doc.World().sprites[0].sector == 0);
    assert(doc.World().sprites[0].position.z == 8192.0);
    assert(!doc.MoveSprite(0, 5000, 5000)); // leaving the map is refused
    assert(doc.MoveSprite(0, 256, 256));
    assert(doc.PickSprite(260, 250, 16.0) == 0);
    assert(doc.PickSprite(900, 900, 16.0) < 0);
    assert(doc.DeleteSprite(0));
    assert(doc.World().sprites.empty());
    assert(!doc.DeleteSprite(0));
}

static void TestUndoRedo()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    assert(!doc.CanUndo() && !doc.CanRedo());

    doc.BeginEdit();
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    doc.BeginEdit();
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    assert(doc.IsDirty());

    assert(doc.Undo());
    assert(doc.World().sectors.size() == 1 && doc.World().walls.size() == 4);
    for (const BuildWall &wall : doc.World().walls) assert(wall.nextWall < 0);
    ExpectSound(doc);
    assert(doc.Redo());
    assert(doc.World().sectors.size() == 2);
    ExpectSound(doc);
    assert(doc.Undo() && doc.Undo());
    assert(doc.World().sectors.empty() && doc.World().walls.empty());
    assert(!doc.Undo());
    assert(doc.Redo());

    // A new edit clears the redo stack.
    doc.BeginEdit();
    assert(doc.AddSector(Square(0, 2000, 500, 2500, true), -8192, 8192, 0, 0, 0) >= 0);
    assert(!doc.CanRedo());

    // A failed edit can be discarded without leaving an undo step behind.
    doc.Undo();
    doc.Undo();
    const bool couldUndo = doc.CanUndo();
    doc.BeginEdit();
    doc.DiscardEdit();
    assert(doc.CanUndo() == couldUndo);

    // The undo history is bounded.
    for (int i = 0; i < 500; ++i) doc.BeginEdit();
    int steps = 0;
    while (doc.Undo()) ++steps;
    assert(steps <= 200);
}

static void TestSaveLoad(const fs::path &directory)
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 4, 5, 6) == 0);
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8000, 7000, 4, 5, 6) == 1);
    assert(doc.AddSprite(500, 500, 12) == 0);
    doc.SetPlayerStart(1500, 500, 1024);
    doc.World().sectors[1].lotag = 77;

    const fs::path path = directory / "editor_roundtrip.map";
    std::string error;
    assert(doc.Save(path, &error));
    // Build v7 layout: 22-byte header, 40-byte sectors, 32-byte walls, 44-byte sprites.
    assert(fs::file_size(path) == 22u + 40u * 2u + 2u + 32u * 8u + 2u + 44u * 1u);
    assert(!doc.IsDirty());
    assert(doc.GetPath() == path);

    const BuildCamera originalCamera = doc.World().camera;
    const fs::path autosavePath = directory / "editor_roundtrip.autosave.map";
    doc.MarkModified();
    assert(doc.SaveCopy(autosavePath, &error));
    assert(fs::exists(autosavePath));
    assert(fs::file_size(autosavePath) == fs::file_size(path));
    assert(doc.IsDirty());
    assert(doc.GetPath() == path);
    assert(doc.World().camera.position.x == originalCamera.position.x);
    assert(doc.World().camera.position.y == originalCamera.position.y);
    assert(doc.World().camera.position.z == originalCamera.position.z);
    assert(doc.World().camera.sector == originalCamera.sector);
    fs::remove(autosavePath);

    doc.New();
    assert(doc.World().sectors.empty() && doc.GetPath().empty());
    assert(doc.Load(path, &error));
    assert(doc.World().sectors.size() == 2);
    assert(doc.World().walls.size() == 8);
    assert(doc.World().sprites.size() == 1);
    assert(doc.World().sprites[0].texture == 12);
    assert(doc.World().sectors[1].lotag == 77);
    assert(doc.World().sectors[1].floorZ == 7000);
    assert(doc.World().camera.sector == 1);
    assert(doc.World().camera.angle == 1024);
    ExpectSound(doc);

    assert(!doc.Load(directory / "does_not_exist.map", &error));
    assert(!error.empty());
    fs::remove(path);
}

static void TestFixtureMap(const fs::path &fixtures)
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    std::string error;
    assert(doc.Load(fixtures / "nukeland.map", &error));
    assert(!doc.World().sectors.empty());
    assert(!doc.IsDirty());
    const std::vector<std::string> problems = doc.Validate();
    for (const std::string &problem : problems) std::cerr << "fixture problem: " << problem << '\n';
    assert(problems.empty());

    // Validation reports corruption instead of crashing.
    doc.World().walls[0].nextWall = 2;
    doc.World().walls[0].nextSector = 0;
    assert(!doc.Validate().empty());
    doc.World().walls[0].nextWall = 100000;
    assert(!doc.Validate().empty());
    doc.World().sectors[0].wallCount += 50;
    assert(!doc.Validate().empty());
}

static void TestWholeMapVisibility()
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    EditorDocument doc(engine);
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    assert(doc.AddSector(Square(8192, 0, 9216, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    doc.SetPlayerStart(512, 512, 0);

    BuildPortalVisibility *visibility = engine.GetExports().portalVisibility;
    assert(visibility != nullptr);
    BuildViewport viewport;
    viewport.width = 800;
    viewport.height = 600;
    assert(visibility->Scan(doc.World().camera, viewport));
    const auto &gameStates = visibility->GetSectorStates();
    assert(gameStates.size() == 2);
    assert(gameStates[0].visible);
    assert(!gameStates[1].visible);

    assert(visibility->ScanAll(viewport));
    const auto &editorStates = visibility->GetSectorStates();
    assert(editorStates.size() == 2);
    assert(editorStates[0].visible && editorStates[1].visible);
    for (std::size_t sector = 0; sector < editorStates.size(); ++sector)
    {
        const auto &rectangles = visibility->GetScissorRectangles(sector);
        assert(rectangles.size() == 1);
        assert(rectangles[0].x == 0 && rectangles[0].y == 0);
        assert(rectangles[0].width == 800 && rectangles[0].height == 600);
    }
}

static void TestUiSmoke(const fs::path &temporary)
{
    BuildEngine engine;
    assert(engine.ConfigureRenderer(nullptr));
    assert(engine.Initialize());
    BuildCamera cameraDefaults;
    assert(std::fabs(cameraDefaults.nearClipPlane - 0.01) < 1.0e-9);
    assert(std::fabs(cameraDefaults.farClipPlane - 10000.0) < 1.0e-9);
    cameraDefaults.nearClipPlane = 0.25;
    cameraDefaults.farClipPlane = 131072.0;
    assert(cameraDefaults.nearClipPlane < cameraDefaults.farClipPlane);
    EditorDocument doc(engine);
    assert(EditorUi::ShouldPauseGameAudio(false, false));
    assert(EditorUi::ShouldPauseGameAudio(true, true));
    assert(!EditorUi::ShouldPauseGameAudio(true, false));

    BuildDebugOverlay *debugOverlay = engine.GetExports().debugOverlay;
    assert(debugOverlay != nullptr);
    debugOverlay->SetConsoleOpen(true);
    assert(debugOverlay->IsConsoleOpen());
    debugOverlay->SetConsoleEnabled(false);
    assert(!debugOverlay->IsConsoleOpen());
    debugOverlay->SetConsoleOpen(true);
    assert(!debugOverlay->IsConsoleOpen());
    debugOverlay->SetConsoleEnabled(true);
    debugOverlay->SetConsoleOpen(false);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui_ImplNull_Init();
    {
        EditorUi ui(doc);
        ui.SetProjectDirectory(temporary);
        ui.LoadSettings("showEmptyTiles=0\n");
        assert(ui.SaveSettings().find("showEmptyTiles=0\n") != std::string::npos);
        ui.LoadSettings(
            "showEmptyTiles=1\n"
            "grid=384\n"
            "cameraNear=0.25\n"
            "cameraFar=131072\n"
            "cameraMoveSpeed=5000\n"
            "cameraZoomSpeed=2.5\n"
            "autosaveEnabled=0\n"
            "autosaveIntervalMinutes=12\n"
            "autosaveFolder=EditorSaves\n");
        const std::string savedSettings = ui.SaveSettings();
        assert(savedSettings.find("grid=384\n") != std::string::npos);
        assert(savedSettings.find("cameraNear=0.250000\n") != std::string::npos);
        assert(savedSettings.find("cameraFar=131072.000000\n") != std::string::npos);
        assert(savedSettings.find("cameraMoveSpeed=5000.000000\n") != std::string::npos);
        assert(savedSettings.find("cameraZoomSpeed=2.500000\n") != std::string::npos);
        assert(savedSettings.find("autosaveEnabled=0\n") != std::string::npos);
        assert(savedSettings.find("autosaveIntervalMinutes=12\n") != std::string::npos);
        assert(savedSettings.find("autosaveFolder=EditorSaves\n") != std::string::npos);
        assert((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) != 0);
        ui.SetConsole(engine.GetExports().console);
        BuildConsole gameConsole;
        gameConsole.AddLog("Game console test entry");
        ui.SetAdditionalConsole(&gameConsole);
        ui.ToggleConsole();
        assert(ui.IsConsoleOpen());
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ui.Draw();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        // The Game window is created after Map view, so let ImGui apply the
        // requested startup focus before checking which dock tab is selected.
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ui.Draw();
        const ImGuiWindow *initialMapWindow = ImGui::FindWindowByName("Map view");
        const ImGuiWindow *initialGameWindow = ImGui::FindWindowByName("Game");
        assert(initialMapWindow != nullptr && initialGameWindow != nullptr);
        assert(initialMapWindow->DockId != 0);
        assert(initialGameWindow->DockId == initialMapWindow->DockId);
        assert(initialMapWindow->DockTabIsVisible);
        assert(!initialGameWindow->DockTabIsVisible);
        assert(!ui.IsGameViewportVisible());
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
        ui.ToggleConsole();
        assert(!ui.IsConsoleOpen());

        const fs::path recentItemsFile = temporary / "build_editor_recent" / "recent_maps.txt";
        ui.SetRecentItemsFile(recentItemsFile);
        ui.RememberRecentItem(temporary / "first.map");
        ui.RememberRecentItem(temporary / "second.map");
        {
            std::ifstream recentItems(recentItemsFile);
            std::string firstRecentItem;
            assert(std::getline(recentItems, firstRecentItem));
            assert(BuildPathFromUtf8(firstRecentItem) == fs::absolute(temporary / "second.map").lexically_normal());
        }
        int uploads = 0;
        int releases = 0;
        ui.SetTextureCallbacks(
            [&uploads](const std::uint8_t *rgba, int w, int h) -> std::uint64_t
            {
                assert(rgba != nullptr && w > 0 && h > 0);
                return static_cast<std::uint64_t>(++uploads);
            },
            [&releases](std::uint64_t) { ++releases; });

        // Content so every inspector section has something to draw.
        doc.BeginEdit();
        assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
        doc.SetPlayerStart(512, 512, 0);
        assert(doc.World().camera.sector == 0);
        assert(doc.AddSprite(512, 512, 1) == 0);
        doc.World().sectors[0].floorFlags = static_cast<std::uint16_t>(
            doc.World().sectors[0].floorFlags | 2u);
        doc.World().sectors[0].floorSlope = 16;
        ui.SetThreeDMode(true);
        assert(ui.IsThreeDMode());
        assert(ui.GetThreeDCamera().sector == -1);
        assert(std::fabs(ui.GetThreeDCamera().nearClipPlane - 0.25) < 1.0e-9);
        assert(std::fabs(ui.GetThreeDCamera().farClipPlane - 131072.0) < 1.0e-9);
        assert(ui.GetThreeDCamera().position.z < doc.World().sectors[0].ceilingZ - 10000.0);
        assert(ui.GetThreeDCamera().position.z > doc.World().sectors[0].ceilingZ - 30000.0);
        assert(engine.GetExports().console->ExecuteLine("map_check"));
        doc.Selection().sector = 0;
        doc.Selection().wall = 0;
        doc.Selection().sprites.insert(0);
        doc.Selection().vertices.insert(0);

        // Give the browser a tile.
        BuildTile tile;
        tile.width = 4;
        tile.height = 3;
        tile.pixels.assign(12, 7);
        doc.World().tiles.resize(2);
        doc.World().tiles[0].animation = 65u;
        doc.World().tiles[1] = tile;
        BuildArtManager *art = engine.GetExports().art;
        assert(art != nullptr);
        assert(art->GetAnimatedTile(0, 0) == 0);
        assert(art->GetAnimatedTile(0, 1) == 1);

        const std::uint64_t animationClock = doc.World().animationClock;
        assert(!engine.GetExports().view->RenderEditorFrame(false));
        assert(doc.World().animationClock == animationClock);
        assert(!engine.GetExports().view->RenderEditorFrame(true));
        assert(doc.World().animationClock == animationClock + 1u);

        const EditorUi::Tool tools[] = {EditorUi::Tool::Select, EditorUi::Tool::DrawSector, EditorUi::Tool::AddSprite, EditorUi::Tool::PlayerStart};
        BuildVector3 cameraBeforeZoom;
        for (int frame = 0; frame < 12; ++frame)
        {
            if (frame == 5) ui.SetThreeDMode(false);
            ui.SetTool(tools[frame % 4]);
            ImGui_ImplNull_NewFrame();
            if (frame == 1)
            {
                const std::array<float, 4> &bounds = ui.GetThreeDViewportBounds();
                ImGuiIO &io = ImGui::GetIO();
                io.AddMousePosEvent(bounds[0] + bounds[2] * 0.5f,
                    bounds[1] + bounds[3] * 0.5f);
            }
            if (frame == 2)
                ImGui::GetIO().AddMouseWheelEvent(0.0f, 1.0f);
            ImGui::NewFrame();
            if (frame == 2) ImGui::GetIO().WantTextInput = true;
            ui.Draw();
            assert(!ui.IsGameViewportVisible());
            const ImGuiWindow *mapViewWindow = ImGui::FindWindowByName("Map view");
            assert(mapViewWindow != nullptr);
            if (frame >= 5)
                assert((mapViewWindow->Flags & ImGuiWindowFlags_NoBackground) == 0);
            if (frame == 0)
                assert(ui.GetThreeDCamera().horizon < 50);
            if (frame == 1)
                cameraBeforeZoom = ui.GetThreeDCamera().position;
            if (frame == 2)
            {
                const BuildVector3 &cameraAfterZoom = ui.GetThreeDCamera().position;
                const double horizontalMovement = std::hypot(
                    cameraAfterZoom.x - cameraBeforeZoom.x,
                    cameraAfterZoom.y - cameraBeforeZoom.y);
                const double verticalMovement = std::fabs(
                    cameraAfterZoom.z - cameraBeforeZoom.z);
                assert(horizontalMovement > 0.0);
                assert(verticalMovement > horizontalMovement);
            }
            ImGui::Render();
            ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
        }
        assert(uploads == 1);       // cached after the first upload
        assert(!ui.WantsQuit());
        assert(ui.GetTitle().find("untitled") != std::string::npos);
        assert(ui.GetTitle().find('*') != std::string::npos); // the edits above made it dirty

        // Find a wall that is actually visible from the current editor camera.
        ui.SetThreeDMode(true);
        ui.SetTool(EditorUi::Tool::Select);
        doc.World().sprites.clear();
        doc.Selection().Clear();

        // Restore the fitted camera after the earlier zoom interaction test.
        ui.FitView();
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ui.Draw();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        BuildGeometry *geometry = engine.GetExports().geometry;
        assert(geometry != nullptr);
        const BuildCamera pickCamera = ui.GetThreeDCamera();
        const std::array<float, 4> pickBounds = ui.GetThreeDViewportBounds();
        const double aspect = static_cast<double>(pickBounds[2]) / pickBounds[3];
        const double tanHorizontal = std::tan(pickCamera.fieldOfView *
            3.14159265358979323846 / 360.0);
        const double tanVertical = tanHorizontal / aspect;
        const double horizonShift = 1.0 - 2.0 *
            static_cast<double>(pickCamera.horizon) / 200.0;
        const double pickYaw = static_cast<double>(pickCamera.angle & 2047) *
            (2.0 * 3.14159265358979323846 / 2048.0);
        const double cosineYaw = std::cos(pickYaw);
        const double sineYaw = std::sin(pickYaw);
        const double maximumDistance = std::max(1000000.0, pickCamera.farClipPlane);

        // Target the middle of the sector's left wall instead of searching
        // for whichever wall happens to be visible from the current camera.
        const BuildVector3 wallTarget{ 0.0, 512.0, 0.0 };
        const double relativeX = (wallTarget.x - pickCamera.position.x) / 1024.0;
        const double relativeY = (wallTarget.y - pickCamera.position.y) / 1024.0;
        const double relativeZ = (wallTarget.z - pickCamera.position.z) / 16384.0;
        const double wallDepth = cosineYaw * relativeX + sineYaw * relativeY;
        const double wallRight = -sineYaw * relativeX + cosineYaw * relativeY;
        const double wallUp = -relativeZ;
        const double wallNdcX = wallRight / (wallDepth * tanHorizontal);
        const double wallNdcY = wallUp / (wallDepth * tanVertical) + horizonShift;
        assert(wallDepth > pickCamera.nearClipPlane + 1.0);
        assert(wallNdcX > -0.8 && wallNdcX < 0.8);
        assert(wallNdcY > -0.8 && wallNdcY < 0.8);

        const double screenX = (wallNdcX + 1.0) * 0.5;
        const double screenY = (1.0 - wallNdcY) * 0.5;
        const BuildVector3 pickDirection{
            cosineYaw - sineYaw * wallNdcX * tanHorizontal,
            sineYaw + cosineYaw * wallNdcX * tanHorizontal,
            (horizonShift - wallNdcY) * tanVertical * 16.0
        };
        const BuildRayHit pickedWall = geometry->HitScan(
            pickCamera.position, 0, pickDirection, maximumDistance, false);
        assert(pickedWall.hit);
        assert(pickedWall.sector == 0);
        assert(pickedWall.wall == 3);
        assert(std::fabs(pickedWall.position.x - wallTarget.x) < 0.01);
        assert(std::fabs(pickedWall.position.y - wallTarget.y) < 0.01);
        assert(std::fabs(pickedWall.position.z - wallTarget.z) < 0.01);
        const ImVec2 pickPosition(
            pickBounds[0] + static_cast<float>(screenX * pickBounds[2]),
            pickBounds[1] + static_cast<float>(screenY * pickBounds[3]));
        ImGui_ImplNull_NewFrame();
        ImGui::GetIO().AddMousePosEvent(pickPosition.x, pickPosition.y);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        ImGui::NewFrame();
        ui.Draw();
        assert(doc.Selection().sector == pickedWall.sector);
        assert(doc.Selection().wall == pickedWall.wall);
        assert(doc.Selection().surface == EditorSelection::Surface::None);
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        ImGui_ImplNull_NewFrame();
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        ImGui::NewFrame();
        ui.Draw();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        BuildSprite wallSprite;
        // Place the sprite on the camera side of the wall, within boundary tolerance.
        const BuildVector3 spriteCenter{
            -32.0, wallTarget.y, wallTarget.z
        };
        const double spriteX = spriteCenter.x;
        const double spriteY = spriteCenter.y;
        const double spriteCenterZ = spriteCenter.z;
        wallSprite.position = {
            spriteX,
            spriteY,
            spriteCenterZ + static_cast<double>(doc.World().tiles[1].height) * 2.0 * 255.0
        };
        wallSprite.sector = static_cast<std::int16_t>(pickedWall.sector);
        wallSprite.texture = 1;
        wallSprite.flags = 0;
        wallSprite.angle = static_cast<std::int16_t>(pickCamera.angle);
        wallSprite.xRepeat = 255;
        wallSprite.yRepeat = 255;
        doc.World().sprites.push_back(wallSprite);
        doc.Selection().Clear();

        const BuildCamera &spritePickCamera = ui.GetThreeDCamera();
        const double spriteRelativeX = (spriteX - spritePickCamera.position.x) / 1024.0;
        const double spriteRelativeY = (spriteY - spritePickCamera.position.y) / 1024.0;
        const double spriteDepth = cosineYaw * spriteRelativeX +
            sineYaw * spriteRelativeY;
        const double spriteRight = -sineYaw * spriteRelativeX +
            cosineYaw * spriteRelativeY;
        const double spriteUp = -(spriteCenterZ - spritePickCamera.position.z) / 16384.0;
        const double spriteNdcX = spriteRight / (spriteDepth * tanHorizontal);
        const double spriteNdcY = spriteUp / (spriteDepth * tanVertical) + horizonShift;
        const ImVec2 spritePickPosition(
            pickBounds[0] + static_cast<float>((spriteNdcX + 1.0) * 0.5 * pickBounds[2]),
            pickBounds[1] + static_cast<float>((1.0 - spriteNdcY) * 0.5 * pickBounds[3]));
        assert(spriteDepth > spritePickCamera.nearClipPlane);
        assert(spriteNdcX > -1.0 && spriteNdcX < 1.0);
        assert(spriteNdcY > -1.0 && spriteNdcY < 1.0);

        const BuildVector3 spritePickDirection{
            cosineYaw - sineYaw * spriteNdcX * tanHorizontal,
            sineYaw + cosineYaw * spriteNdcX * tanHorizontal,
            (horizonShift - spriteNdcY) * tanVertical * 16.0
        };
        const BuildRayHit spriteWallHit = geometry->HitScan(
            spritePickCamera.position, pickedWall.sector,
            spritePickDirection, maximumDistance, false);
        assert(spriteWallHit.hit);
        assert(spriteWallHit.wall == pickedWall.wall);
        const BuildVector3 wallFromCamera{
            (spriteWallHit.position.x - spritePickCamera.position.x) / 1024.0,
            -(spriteWallHit.position.z - spritePickCamera.position.z) / 16384.0,
            (spriteWallHit.position.y - spritePickCamera.position.y) / 1024.0
        };
        const BuildVector3 spriteRayDirection{
            cosineYaw - sineYaw * spriteNdcX * tanHorizontal,
            (spriteNdcY - horizonShift) * tanVertical,
            sineYaw + cosineYaw * spriteNdcX * tanHorizontal
        };
        const double spriteRayLengthSquared =
            spriteRayDirection.x * spriteRayDirection.x +
            spriteRayDirection.y * spriteRayDirection.y +
            spriteRayDirection.z * spriteRayDirection.z;
        const double spriteWallDepth =
            (wallFromCamera.x * spriteRayDirection.x +
             wallFromCamera.y * spriteRayDirection.y +
             wallFromCamera.z * spriteRayDirection.z) / spriteRayLengthSquared;
        assert(spriteDepth < spriteWallDepth - 0.01);
        ImGui_ImplNull_NewFrame();
        ImGui::GetIO().AddMousePosEvent(spritePickPosition.x, spritePickPosition.y);
        ImGui::GetIO().AddMouseButtonEvent(0, true);
        ImGui::NewFrame();
        ui.Draw();
        assert(doc.Selection().sprites.count(0) == 1);
        assert(doc.Selection().sector == pickedWall.sector);
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        ImGui_ImplNull_NewFrame();
        ImGui::GetIO().AddMouseButtonEvent(0, false);
        ImGui::NewFrame();
        ui.Draw();
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        // The inspector must not have altered the document.
        ExpectSound(doc);

        ui.SetThreeDMode(false);
        assert(!ui.IsThreeDMode());
        ui.SetGameManifestPath(temporary / "game.json");
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ui.Draw();
        assert(!ui.IsGameViewportVisible());
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        // Configuring a game manifest must not override the default Map tab.
        ImGui_ImplNull_NewFrame();
        ImGui::NewFrame();
        ui.Draw();
        assert(!ui.IsGameViewportVisible());
        const ImGuiWindow *mapTabWindow = ImGui::FindWindowByName("Map view");
        assert(mapTabWindow != nullptr);
        ImGui::Render();
        ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());

        ui.ClearTextures();
        assert(releases == 1);
        ui.SetTextureCallbacks({}, {});
    }
    ImGui_ImplNull_Shutdown();
    ImGui::DestroyContext();
}

static void WriteBytes(const fs::path &path, const std::string &bytes)
{
    std::ofstream out(path, std::ios::binary);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

static std::string GroupWithEntry(const std::string &name)
{
    std::string data("KenSilverman", 12);
    data.append({1, 0, 0, 0});
    std::string record(12, '\0');
    record.replace(0, name.size(), name);
    data += record;
    data.append({0, 0, 0, 0}); // entry size
    return data;
}

static void TestDataDiscovery(const fs::path &temporary)
{
    const fs::path root = temporary / "build_editor_discovery";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "loose", ec);
    fs::create_directories(root / "nested" / "game", ec);
    fs::create_directories(root / "empty", ec);
    fs::create_directories(root / "wronggrp", ec);
    fs::create_directories(root / "project" / "Data", ec);

    WriteBytes(root / "loose" / "TILES000.ART", "x");
    WriteBytes(root / "nested" / "game" / "Game.GRP", GroupWithEntry("tiles000.art"));
    WriteBytes(root / "wronggrp" / "other.grp", GroupWithEntry("e1l1.map"));
    WriteBytes(root / "empty" / "readme.txt", "x");
    WriteBytes(root / "project" / "Data" / "TILES000.ART", "x");

    EditorDataCandidate candidate;
    assert(EditorDataDiscovery::Inspect(root / "loose", candidate));
    assert(candidate.archive.empty());
    assert(candidate.directory == root / "loose");
    assert(candidate.dataDirectory == root / "loose");
    assert(EditorDataDiscovery::Inspect(root / "project", candidate));
    assert(candidate.directory == root / "project");
    assert(candidate.dataDirectory == root / "project" / "Data");
    assert(EditorDataDiscovery::Inspect(root / "nested" / "game", candidate));
    assert(candidate.archive.filename() == "Game.GRP");
    assert(candidate.label == "Game.GRP");
    assert(!EditorDataDiscovery::Inspect(root / "wronggrp", candidate));
    assert(!EditorDataDiscovery::Inspect(root / "empty", candidate));
    assert(!EditorDataDiscovery::Inspect(root / "missing", candidate));

    // The same folder reached through two roots is reported once, and the
    // depth limit keeps the nested game folder out of a depth-1 scan.
    const auto found = EditorDataDiscovery::Scan({root, root / "loose", root / "does-not-exist"}, 2);
    assert(found.size() == 3);
    assert(std::count_if(found.begin(), found.end(), [&](const EditorDataCandidate &entry)
        { return entry.directory == root / "project"; }) == 1);
    assert(EditorDataDiscovery::Scan({root}, 1).size() == 2);

#if defined(_WIN32)
    _putenv_s("BUILD_GAME_DIR", root.string().c_str());
#else
    setenv("BUILD_GAME_DIR", root.string().c_str(), 1);
#endif
    const std::vector<fs::path> defaultRoots = EditorDataDiscovery::DefaultRoots(root / "BuildEditor");
    assert(!defaultRoots.empty());
    assert(defaultRoots.front() == root);
#if defined(_WIN32)
    _putenv_s("BUILD_GAME_DIR", "");
#else
    unsetenv("BUILD_GAME_DIR");
#endif

    const fs::path choice = root / "prefs" / "game_dir.txt";
    fs::path loaded;
    assert(!EditorDataDiscovery::LoadChoice(choice, loaded));
    assert(EditorDataDiscovery::SaveChoice(choice, root / "loose"));
    assert(EditorDataDiscovery::LoadChoice(choice, loaded));
    assert(loaded == root / "loose");
    fs::remove_all(root, ec);
}

int RunBuildEditorTests()
{
    const fs::path fixtures = fs::path(BUILD_TEST_FIXTURE_DIR);
    const fs::path temporary = fs::temp_directory_path();

    TestUtf8PathConversions();
    TestSnap();
    TestAddSector();
    TestLinkingAndSplit();
    TestDeleteSector();
    TestSprites();
    TestUndoRedo();
    TestSaveLoad(temporary);
    TestFixtureMap(fixtures);
    TestWholeMapVisibility();
    TestUiSmoke(temporary);
    TestDataDiscovery(temporary);

    std::cout << "BuildEditor tests passed\n";
    return 0;
}
