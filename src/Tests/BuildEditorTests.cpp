/**
 * @file BuildEditorTests.cpp
 * @brief Tests map editing, document changes and editor data handling.
 */
#include "EditorDocument.h"
#include "EditorUi.h"

#include <imgui.h>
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

/**
 * @brief Handles square for this part of the project.
 * @param x0 The x0 value used by this operation.
 * @param y0 The y0 value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param clockwise The clockwise value used by this operation.
 * @return The square value.
 */
static std::vector<EditorPoint> Square(std::int32_t x0, std::int32_t y0, std::int32_t x1, std::int32_t y1, bool clockwise)
{
    std::vector<EditorPoint> points{{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}};
    if (!clockwise) std::reverse(points.begin(), points.end());
    return points;
}

/**
 * @brief Handles expect sound for this part of the project.
 * @param doc The doc value used by this operation.
 */
static void ExpectSound(const EditorDocument &doc)
{
    const std::vector<std::string> problems = doc.Validate();
    for (const std::string &problem : problems) std::cerr << "problem: " << problem << '\n';
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(problems.empty());
}

/**
 * @brief Handles area2 for this part of the project.
 * @param world Map and world data used by this operation.
 * @param sector Index of the map sector for this position.
 * @return The area2 value.
 */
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

/**
 * @brief Handles test snap for this part of the project.
 */
static void TestSnap()
{
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(0, 64) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(31, 64) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(32, 64) == 64);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(-31, 64) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(-33, 64) == -64);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(-96, 64) == -64 || EditorDocument::Snap(-96, 64) == -128);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(37, 1) == 37);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDocument::Snap(37, 0) == 37);
}

/**
 * @brief Handles test add sector for this part of the project.
 */
static void TestAddSector()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    std::string error;

    // Either input winding produces the same stored winding.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 1, 2, 3, &error) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(2048, 0, 3072, 1024, false), -8192, 8192, 1, 2, 3, &error) == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Area2(doc.World(), 0) > 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Area2(doc.World(), 1) > 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param ceilingTexture The ceiling texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[0].ceilingTexture == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param floorTexture The floor texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[0].floorTexture == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param texture The texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().walls[0].texture == 3);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Failures leave the map untouched.
    const std::size_t walls = doc.World().walls.size();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector({{0, 0}, {10, 10}}, -8192, 8192, 0, 0, 0, &error) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector({{0, 0}, {10, 0}, {20, 0}}, -8192, 8192, 0, 0, 0, &error) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(error.find("area") != std::string::npos);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector({{0, 0}, {100, 100}, {100, 0}, {0, 50}}, -8192, 8192, 0, 0, 0, &error) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(error.find("crosses") != std::string::npos);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(5000, 0, 6000, 1000, true), 8192, -8192, 0, 0, 0, &error) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().walls.size() == walls);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 2);

    // Repeated points are collapsed.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector({{0, 4096}, {0, 4096}, {512, 4096}, {512, 5000}, {0, 5000}, {0, 4096}}, -8192, 8192, 0, 0, 0, &error) == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param wallCount The wall count value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[2].wallCount == 4);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);
}

/**
 * @brief Handles test linking and split for this part of the project.
 */
static void TestLinkingAndSplit()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    // Shares the x == 1024 edge with the first sector.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);

    int portals = 0;
    for (const BuildWall &wall : doc.World().walls) portals += wall.nextWall >= 0 ? 1 : 0;
    /**
     * @brief Handles assert for this part of the project.
     * @param portals The portals value used by this operation.
     * @return The assert value.
     */
    assert(portals == 2);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Find the shared wall of sector 0 and split it.
    std::int32_t shared = -1;
    const BuildSector &first = doc.World().sectors[0];
    for (std::uint32_t i = 0; i < first.wallCount; ++i)
        if (doc.World().walls[first.firstWall + i].nextWall >= 0) shared = static_cast<std::int32_t>(first.firstWall + i);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(shared >= 0);

    const std::size_t wallsBefore = doc.World().walls.size();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.SplitWall(shared, 1024, 512) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().walls.size() == wallsBefore + 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param wallCount The wall count value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[0].wallCount == 5);
    /**
     * @brief Handles assert for this part of the project.
     * @param wallCount The wall count value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[1].wallCount == 5);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Splitting at an existing vertex is refused.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.SplitWall(0, doc.World().walls[0].x, doc.World().walls[0].y) < 0);

    // Moving the shared vertex moves it in both sectors.
    const std::int32_t vertex = doc.PickVertex(1024, 512, 4.0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(vertex >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.MoveVertex(vertex, 1100, 512));
    int moved = 0;
    for (const BuildWall &wall : doc.World().walls) moved += (wall.x == 1100 && wall.y == 512) ? 1 : 0;
    /**
     * @brief Handles assert for this part of the project.
     * @param moved The moved value used by this operation.
     * @return The assert value.
     */
    assert(moved == 2);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Picking.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickVertex(5000, 5000, 10.0) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickWall(512, 2, 10.0) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickSector(512, 512) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickSector(1500, 512) == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickSector(-500, 512) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.SectorOfWall(static_cast<std::int32_t>(doc.World().walls.size()) - 1) == 1);
}

/**
 * @brief Handles test delete sector for this part of the project.
 */
static void TestDeleteSector()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(2048, 0, 3072, 1024, true), -8192, 8192, 0, 0, 0) == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSprite(1500, 500, 7) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSprite(2500, 500, 8) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSprite(100, 100, 9) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param sector Index of the map sector for this position.
     * @return The assert value.
     */
    assert(doc.World().sprites[1].sector == 2);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Remove the middle sector: its sprite goes, neighbours become solid.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.DeleteSector(1));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().walls.size() == 8);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sprites.size() == 2);
    for (const BuildWall &wall : doc.World().walls) assert(wall.nextWall < 0 && wall.nextSector < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param texture The texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sprites[0].texture == 8 && doc.World().sprites[0].sector == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param texture The texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sprites[1].texture == 9 && doc.World().sprites[1].sector == 0);
    /**
     * @brief Sets the player start to the value supplied by the caller.
     * @return The set player start value.
     */
    doc.SetPlayerStart(100, 100, 512);
    /**
     * @brief Handles assert for this part of the project.
     * @param sector Index of the map sector for this position.
     * @return The assert value.
     */
    assert(doc.World().camera.sector == 0);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    // Remove the first; the remaining indices shift down.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.DeleteSector(0));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param firstWall The first wall value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[0].firstWall == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param sector Index of the map sector for this position.
     * @return The assert value.
     */
    assert(doc.World().camera.sector == -1);
    /**
     * @brief Sets the player start to the value supplied by the caller.
     * @return The set player start value.
     */
    doc.SetPlayerStart(2500, 500, 0);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.DeleteSector(5));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.DeleteSector(-1));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.DeleteSector(0));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().walls.empty() && doc.World().sectors.empty());
}

/**
 * @brief Handles test sprites for this part of the project.
 */
static void TestSprites()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSprite(5000, 5000, 1) < 0); // outside every sector
    const std::int32_t sprite = doc.AddSprite(512, 512, 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param sprite The sprite value used by this operation.
     * @return The assert value.
     */
    assert(sprite == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param sector Index of the map sector for this position.
     * @return The assert value.
     */
    assert(doc.World().sprites[0].sector == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @param z The z value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sprites[0].position.z == 8192.0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.MoveSprite(0, 5000, 5000)); // leaving the map is refused
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.MoveSprite(0, 256, 256));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickSprite(260, 250, 16.0) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.PickSprite(900, 900, 16.0) < 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.DeleteSprite(0));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sprites.empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.DeleteSprite(0));
}

/**
 * @brief Handles test undo redo for this part of the project.
 */
static void TestUndoRedo()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.CanUndo() && !doc.CanRedo());

    /**
     * @brief Starts edit.
     * @return The begin edit value.
     */
    doc.BeginEdit();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    /**
     * @brief Starts edit.
     * @return The begin edit value.
     */
    doc.BeginEdit();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.IsDirty());

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Undo());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 1 && doc.World().walls.size() == 4);
    for (const BuildWall &wall : doc.World().walls) assert(wall.nextWall < 0);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Redo());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 2);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Undo() && doc.Undo());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.empty() && doc.World().walls.empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.Undo());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Redo());

    // A new edit clears the redo stack.
    /**
     * @brief Starts edit.
     * @return The begin edit value.
     */
    doc.BeginEdit();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 2000, 500, 2500, true), -8192, 8192, 0, 0, 0) >= 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.CanRedo());

    // A failed edit can be discarded without leaving an undo step behind.
    /**
     * @brief Handles undo for this part of the project.
     * @return The undo value.
     */
    doc.Undo();
    /**
     * @brief Handles undo for this part of the project.
     * @return The undo value.
     */
    doc.Undo();
    const bool couldUndo = doc.CanUndo();
    /**
     * @brief Starts edit.
     * @return The begin edit value.
     */
    doc.BeginEdit();
    /**
     * @brief Handles discard edit for this part of the project.
     * @return The discard edit value.
     */
    doc.DiscardEdit();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.CanUndo() == couldUndo);

    // The undo history is bounded.
    for (int i = 0; i < 500; ++i) doc.BeginEdit();
    int steps = 0;
    while (doc.Undo()) ++steps;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(steps <= 200);
}

/**
 * @brief Handles test save load for this part of the project.
 * @param directory The directory value used by this operation.
 */
static void TestSaveLoad(const fs::path &directory)
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 4, 5, 6) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(1024, 0, 2048, 1024, true), -8000, 7000, 4, 5, 6) == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSprite(500, 500, 12) == 0);
    /**
     * @brief Sets the player start to the value supplied by the caller.
     * @return The set player start value.
     */
    doc.SetPlayerStart(1500, 500, 1024);
    /**
     * @brief Handles world for this part of the project.
     * @return The world value.
     */
    doc.World().sectors[1].lotag = 77;

    const fs::path path = directory / "editor_roundtrip.map";
    std::string error;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Save(path, &error));
    // Build v7 layout: 22-byte header, 40-byte sectors, 32-byte walls, 44-byte sprites.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(fs::file_size(path) == 22u + 40u * 2u + 2u + 32u * 8u + 2u + 44u * 1u);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.IsDirty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.GetPath() == path);

    /**
     * @brief Handles new for this part of the project.
     * @return The new value.
     */
    doc.New();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.empty() && doc.GetPath().empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Load(path, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sectors.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().walls.size() == 8);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.World().sprites.size() == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param texture The texture value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sprites[0].texture == 12);
    /**
     * @brief Handles assert for this part of the project.
     * @param lotag The lotag value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[1].lotag == 77);
    /**
     * @brief Handles assert for this part of the project.
     * @param floorZ The floor z value used by this operation.
     * @return The assert value.
     */
    assert(doc.World().sectors[1].floorZ == 7000);
    /**
     * @brief Handles assert for this part of the project.
     * @param sector Index of the map sector for this position.
     * @return The assert value.
     */
    assert(doc.World().camera.sector == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param angle Direction in Build's angle units.
     * @return The assert value.
     */
    assert(doc.World().camera.angle == 1024);
    /**
     * @brief Handles expect sound for this part of the project.
     * @param doc The doc value used by this operation.
     * @return The expect sound value.
     */
    ExpectSound(doc);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.Load(directory / "does_not_exist.map", &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!error.empty());
    fs::remove(path);
}

/**
 * @brief Handles test fixture map for this part of the project.
 * @param fixtures The fixtures value used by this operation.
 */
static void TestFixtureMap(const fs::path &fixtures)
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    std::string error;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.Load(fixtures / "nukeland.map", &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.World().sectors.empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.IsDirty());
    const std::vector<std::string> problems = doc.Validate();
    for (const std::string &problem : problems) std::cerr << "fixture problem: " << problem << '\n';
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(problems.empty());

    // Validation reports corruption instead of crashing.
    /**
     * @brief Handles world for this part of the project.
     * @return The world value.
     */
    doc.World().walls[0].nextWall = 2;
    /**
     * @brief Handles world for this part of the project.
     * @return The world value.
     */
    doc.World().walls[0].nextSector = 0;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.Validate().empty());
    /**
     * @brief Handles world for this part of the project.
     * @return The world value.
     */
    doc.World().walls[0].nextWall = 100000;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.Validate().empty());
    /**
     * @brief Handles world for this part of the project.
     * @return The world value.
     */
    doc.World().sectors[0].wallCount += 50;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!doc.Validate().empty());
}

/**
 * @brief Handles test whole map visibility for this part of the project.
 */
static void TestWholeMapVisibility()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(doc.AddSector(Square(8192, 0, 9216, 1024, true), -8192, 8192, 0, 0, 0) == 1);
    /**
     * @brief Sets the player start to the value supplied by the caller.
     * @return The set player start value.
     */
    doc.SetPlayerStart(512, 512, 0);

    BuildPortalVisibility *visibility = engine.GetExports().portalVisibility;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(visibility != nullptr);
    BuildViewport viewport;
    viewport.width = 800;
    viewport.height = 600;
    /**
     * @brief Handles assert for this part of the project.
     * @param camera Camera state to read or update.
     * @return The assert value.
     */
    assert(visibility->Scan(doc.World().camera, viewport));
    const auto &gameStates = visibility->GetSectorStates();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(gameStates.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param visible The visible value used by this operation.
     * @return The assert value.
     */
    assert(gameStates[0].visible);
    /**
     * @brief Handles assert for this part of the project.
     * @param visible The visible value used by this operation.
     * @return The assert value.
     */
    assert(!gameStates[1].visible);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(visibility->ScanAll(viewport));
    const auto &editorStates = visibility->GetSectorStates();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(editorStates.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param visible The visible value used by this operation.
     * @return The assert value.
     */
    assert(editorStates[0].visible && editorStates[1].visible);
    for (std::size_t sector = 0; sector < editorStates.size(); ++sector)
    {
        const auto &rectangles = visibility->GetScissorRectangles(sector);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(rectangles.size() == 1);
        /**
         * @brief Handles assert for this part of the project.
         * @param x The x value used by this operation.
         * @return The assert value.
         */
        assert(rectangles[0].x == 0 && rectangles[0].y == 0);
        /**
         * @brief Handles assert for this part of the project.
         * @param width Width in pixels.
         * @return The assert value.
         */
        assert(rectangles[0].width == 800 && rectangles[0].height == 600);
    }
}

/**
 * @brief Handles test ui smoke for this part of the project.
 */
static void TestUiSmoke()
{
    BuildEngine engine;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.ConfigureRenderer(nullptr));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(engine.Initialize());
    BuildCamera cameraDefaults;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(std::fabs(cameraDefaults.nearClipPlane - 0.01) < 1.0e-9);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(std::fabs(cameraDefaults.farClipPlane - 10000.0) < 1.0e-9);
    cameraDefaults.nearClipPlane = 0.25;
    cameraDefaults.farClipPlane = 131072.0;
    /**
     * @brief Handles assert for this part of the project.
     * @param farClipPlane The far clip plane value used by this operation.
     * @return The assert value.
     */
    assert(cameraDefaults.nearClipPlane < cameraDefaults.farClipPlane);
    /**
     * @brief Handles doc for this part of the project.
     * @param engine Engine instance used by this example.
     * @return The doc value.
     */
    EditorDocument doc(engine);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    /**
     * @brief Handles im gui_impl null_init for this part of the project.
     * @return The im gui_impl null_init value.
     */
    ImGui_ImplNull_Init();
    {
        /**
         * @brief Handles ui for this part of the project.
         * @param doc The doc value used by this operation.
         * @return The ui value.
         */
        EditorUi ui(doc);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_DockingEnable) != 0);
        /**
         * @brief Sets the console to the value supplied by the caller.
         * @param console The console value used by this operation.
         * @return The set console value.
         */
        ui.SetConsole(engine.GetExports().console);
        int uploads = 0;
        int releases = 0;
        /**
         * @brief Sets the texture callbacks to the value supplied by the caller.
         * @return The set texture callbacks value.
         */
        ui.SetTextureCallbacks(
            [&uploads](const std::uint8_t *rgba, int w, int h) -> std::uint64_t
            {
                /**
                 * @brief Handles assert for this part of the project.
                 * @return The assert value.
                 */
                assert(rgba != nullptr && w > 0 && h > 0);
                return static_cast<std::uint64_t>(++uploads);
            },
            [&releases](std::uint64_t) { ++releases; });

        // Content so every inspector section has something to draw.
        /**
         * @brief Starts edit.
         * @return The begin edit value.
         */
        doc.BeginEdit();
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(doc.AddSector(Square(0, 0, 1024, 1024, true), -8192, 8192, 0, 0, 0) == 0);
        /**
         * @brief Sets the player start to the value supplied by the caller.
         * @return The set player start value.
         */
        doc.SetPlayerStart(512, 512, 0);
        /**
         * @brief Handles assert for this part of the project.
         * @param sector Index of the map sector for this position.
         * @return The assert value.
         */
        assert(doc.World().camera.sector == 0);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(doc.AddSprite(512, 512, 1) == 0);
        /**
         * @brief Handles world for this part of the project.
         * @return The world value.
         */
        doc.World().sectors[0].floorFlags = static_cast<std::uint16_t>(
            /**
             * @brief Handles world for this part of the project.
             * @return The world value.
             */
            doc.World().sectors[0].floorFlags | 2u);
        /**
         * @brief Handles world for this part of the project.
         * @return The world value.
         */
        doc.World().sectors[0].floorSlope = 16;
        /**
         * @brief Sets the three d mode to the value supplied by the caller.
         * @param true The true value used by this operation.
         * @return The set three d mode value.
         */
        ui.SetThreeDMode(true);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(ui.IsThreeDMode());
        /**
         * @brief Handles assert for this part of the project.
         * @param sector Index of the map sector for this position.
         * @return The assert value.
         */
        assert(ui.GetThreeDCamera().sector == -1);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(engine.GetExports().console->ExecuteLine("map_check"));
        /**
         * @brief Selects the requested ion.
         * @return The selection value.
         */
        doc.Selection().sector = 0;
        /**
         * @brief Selects the requested ion.
         * @return The selection value.
         */
        doc.Selection().wall = 0;
        /**
         * @brief Selects the requested ion.
         * @return The selection value.
         */
        doc.Selection().sprites.insert(0);
        /**
         * @brief Selects the requested ion.
         * @return The selection value.
         */
        doc.Selection().vertices.insert(0);

        // Give the browser a tile.
        BuildTile tile;
        tile.width = 4;
        tile.height = 3;
        /**
         * @brief Handles assign for this part of the project.
         * @return The assign value.
         */
        tile.pixels.assign(12, 7);
        /**
         * @brief Handles world for this part of the project.
         * @return The world value.
         */
        doc.World().tiles.resize(3);
        /**
         * @brief Handles world for this part of the project.
         * @return The world value.
         */
        doc.World().tiles[2] = tile;

        const EditorUi::Tool tools[] = {EditorUi::Tool::Select, EditorUi::Tool::DrawSector, EditorUi::Tool::AddSprite, EditorUi::Tool::PlayerStart};
        for (int frame = 0; frame < 12; ++frame)
        {
            if (frame == 5) ui.SetThreeDMode(false);
            /**
             * @brief Sets the tool to the value supplied by the caller.
             * @param tools The tools value used by this operation.
             * @return The set tool value.
             */
            ui.SetTool(tools[frame % 4]);
            /**
             * @brief Handles im gui_impl null_new frame for this part of the project.
             * @return The im gui_impl null_new frame value.
             */
            ImGui_ImplNull_NewFrame();
            ImGui::NewFrame();
            /**
             * @brief Handles draw for this part of the project.
             * @return The draw value.
             */
            ui.Draw();
            ImGui::Render();
            /**
             * @brief Handles im gui_impl null render_render draw data for this part of the project.
             * @return The im gui_impl null render_render draw data value.
             */
            ImGui_ImplNullRender_RenderDrawData(ImGui::GetDrawData());
        }
        /**
         * @brief Handles assert for this part of the project.
         * @param uploads The uploads value used by this operation.
         * @return The assert value.
         */
        assert(uploads == 1);       // cached after the first upload
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!ui.WantsQuit());
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(ui.GetTitle().find("untitled") != std::string::npos);
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(ui.GetTitle().find('*') != std::string::npos); // the edits above made it dirty

        // The inspector must not have altered the document.
        /**
         * @brief Handles expect sound for this part of the project.
         * @param doc The doc value used by this operation.
         * @return The expect sound value.
         */
        ExpectSound(doc);

        /**
         * @brief Clears textures and removes its previous state.
         * @return The clear textures value.
         */
        ui.ClearTextures();
        /**
         * @brief Handles assert for this part of the project.
         * @param releases The releases value used by this operation.
         * @return The assert value.
         */
        assert(releases == 1);
        /**
         * @brief Sets the texture callbacks to the value supplied by the caller.
         * @return The set texture callbacks value.
         */
        ui.SetTextureCallbacks({}, {});
    }
    /**
     * @brief Handles im gui_impl null_shutdown for this part of the project.
     * @return The im gui_impl null_shutdown value.
     */
    ImGui_ImplNull_Shutdown();
    ImGui::DestroyContext();
}

/**
 * @brief Handles write bytes for this part of the project.
 * @param path File path used by this operation.
 * @param bytes The bytes value used by this operation.
 */
static void WriteBytes(const fs::path &path, const std::string &bytes)
{
    /**
     * @brief Handles out for this part of the project.
     * @param path File path used by this operation.
     * @param binary The binary value used by this operation.
     * @return The out value.
     */
    std::ofstream out(path, std::ios::binary);
    /**
     * @brief Handles write for this part of the project.
     * @return The write value.
     */
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

/**
 * @brief Handles group with entry for this part of the project.
 * @param name The name value used by this operation.
 * @return The group with entry value.
 */
static std::string GroupWithEntry(const std::string &name)
{
    /**
     * @brief Handles data for this part of the project.
     * @return The data value.
     */
    std::string data("KenSilverman", 12);
    /**
     * @brief Handles append for this part of the project.
     * @return The append value.
     */
    data.append({1, 0, 0, 0});
    /**
     * @brief Handles record for this part of the project.
     * @return The record value.
     */
    std::string record(12, '\0');
    /**
     * @brief Handles replace for this part of the project.
     * @param name The name value used by this operation.
     * @return The replace value.
     */
    record.replace(0, name.size(), name);
    data += record;
    /**
     * @brief Handles append for this part of the project.
     * @return The append value.
     */
    data.append({0, 0, 0, 0}); // entry size
    return data;
}

/**
 * @brief Handles test data discovery for this part of the project.
 * @param temporary The temporary value used by this operation.
 */
static void TestDataDiscovery(const fs::path &temporary)
{
    const fs::path root = temporary / "build_editor_discovery";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "loose", ec);
    fs::create_directories(root / "nested" / "game", ec);
    fs::create_directories(root / "empty", ec);
    fs::create_directories(root / "wronggrp", ec);

    /**
     * @brief Handles write bytes for this part of the project.
     * @return The write bytes value.
     */
    WriteBytes(root / "loose" / "TILES000.ART", "x");
    /**
     * @brief Handles write bytes for this part of the project.
     * @return The write bytes value.
     */
    WriteBytes(root / "nested" / "game" / "Game.GRP", GroupWithEntry("tiles000.art"));
    /**
     * @brief Handles write bytes for this part of the project.
     * @return The write bytes value.
     */
    WriteBytes(root / "wronggrp" / "other.grp", GroupWithEntry("e1l1.map"));
    /**
     * @brief Handles write bytes for this part of the project.
     * @return The write bytes value.
     */
    WriteBytes(root / "empty" / "readme.txt", "x");

    EditorDataCandidate candidate;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDataDiscovery::Inspect(root / "loose", candidate));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(candidate.archive.empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDataDiscovery::Inspect(root / "nested" / "game", candidate));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(candidate.archive.filename() == "Game.GRP");
    /**
     * @brief Handles assert for this part of the project.
     * @param label The label value used by this operation.
     * @return The assert value.
     */
    assert(candidate.label == "Game.GRP");
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!EditorDataDiscovery::Inspect(root / "wronggrp", candidate));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!EditorDataDiscovery::Inspect(root / "empty", candidate));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!EditorDataDiscovery::Inspect(root / "missing", candidate));

    // The same folder reached through two roots is reported once, and the
    // depth limit keeps the nested game folder out of a depth-1 scan.
    const auto found = EditorDataDiscovery::Scan({root, root / "loose", root / "does-not-exist"}, 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(found.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDataDiscovery::Scan({root}, 1).size() == 1);

#if defined(_WIN32)
    /**
     * @brief Handles _putenv_s for this part of the project.
     * @return The _putenv_s value.
     */
    _putenv_s("BUILD_GAME_DIR", root.string().c_str());
#else
    /**
     * @brief Handles setenv for this part of the project.
     * @return The setenv value.
     */
    setenv("BUILD_GAME_DIR", root.string().c_str(), 1);
#endif
    const std::vector<fs::path> defaultRoots = EditorDataDiscovery::DefaultRoots(root / "BuildEditor");
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!defaultRoots.empty());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(defaultRoots.front() == root);
#if defined(_WIN32)
    /**
     * @brief Handles _putenv_s for this part of the project.
     * @return The _putenv_s value.
     */
    _putenv_s("BUILD_GAME_DIR", "");
#else
    /**
     * @brief Handles unsetenv for this part of the project.
     * @return The unsetenv value.
     */
    unsetenv("BUILD_GAME_DIR");
#endif

    const fs::path choice = root / "prefs" / "game_dir.txt";
    fs::path loaded;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!EditorDataDiscovery::LoadChoice(choice, loaded));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDataDiscovery::SaveChoice(choice, root / "loose"));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(EditorDataDiscovery::LoadChoice(choice, loaded));
    /**
     * @brief Handles assert for this part of the project.
     * @param loaded The loaded value used by this operation.
     * @return The assert value.
     */
    assert(loaded == root / "loose");
    fs::remove_all(root, ec);
}

/**
 * @brief Handles run build editor tests for this part of the project.
 * @return The run build editor tests value.
 */
int RunBuildEditorTests()
{
    const fs::path fixtures = fs::path(BUILD_TEST_FIXTURE_DIR);
    const fs::path temporary = fs::temp_directory_path();

    /**
     * @brief Handles test snap for this part of the project.
     * @return The test snap value.
     */
    TestSnap();
    /**
     * @brief Handles test add sector for this part of the project.
     * @return The test add sector value.
     */
    TestAddSector();
    /**
     * @brief Handles test linking and split for this part of the project.
     * @return The test linking and split value.
     */
    TestLinkingAndSplit();
    /**
     * @brief Handles test delete sector for this part of the project.
     * @return The test delete sector value.
     */
    TestDeleteSector();
    /**
     * @brief Handles test sprites for this part of the project.
     * @return The test sprites value.
     */
    TestSprites();
    /**
     * @brief Handles test undo redo for this part of the project.
     * @return The test undo redo value.
     */
    TestUndoRedo();
    /**
     * @brief Handles test save load for this part of the project.
     * @param temporary The temporary value used by this operation.
     * @return The test save load value.
     */
    TestSaveLoad(temporary);
    /**
     * @brief Handles test fixture map for this part of the project.
     * @param fixtures The fixtures value used by this operation.
     * @return The test fixture map value.
     */
    TestFixtureMap(fixtures);
    /**
     * @brief Handles test whole map visibility for this part of the project.
     * @return The test whole map visibility value.
     */
    TestWholeMapVisibility();
    /**
     * @brief Handles test ui smoke for this part of the project.
     * @return The test ui smoke value.
     */
    TestUiSmoke();
    /**
     * @brief Handles test data discovery for this part of the project.
     * @param temporary The temporary value used by this operation.
     * @return The test data discovery value.
     */
    TestDataDiscovery(temporary);

    std::cout << "BuildEditor tests passed\n";
    return 0;
}
