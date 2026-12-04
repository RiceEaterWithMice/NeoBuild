/**
 * @file EditorDocument.h
 * @brief Defines the map document that owns edited BUILD data, selection, undo history and validation.
 */
#pragma once

#include <Core/BuildEngine.h>

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

/**
 * @brief Stores a 2D map coordinate used when drawing and editing sector outlines.
 */

struct EditorPoint
{
    std::int32_t x = 0;
    std::int32_t y = 0;
};

// What is currently selected. Vertices are identified by the wall that starts
// at them. A sector, a wall and any number of vertices/sprites can be selected.
/**
 * @brief Stores the selected map vertices, wall, sector and sprites.
 */

struct EditorSelection
{
    std::set<std::int32_t> vertices;
    std::set<std::int32_t> sprites;
    std::int32_t wall = -1;
    std::int32_t sector = -1;

    bool Empty() const noexcept { return vertices.empty() && sprites.empty() && wall < 0 && sector < 0; }
    void Clear() noexcept { vertices.clear(); sprites.clear(); wall = -1; sector = -1; }
};

// Map editing logic on top of BuildWorld. Contains no UI or platform code so it
// can be driven from tests. Every mutating call that changes geometry or
// properties is undoable; BeginEdit() marks the start of one undo step.
/**
 * @brief Owns the map being edited, its selection, undo history and validation results.
 */

class EditorDocument
{
public:
    explicit EditorDocument(BuildEngine &engine);

    // File handling.
    /**
     * @brief Starts an empty map and clears the document's selection and edit history.
     */

    void New();
    /**
     * @brief Loads a BUILD map and replaces the current document only after the file has been read successfully.
     * @param path File path used for this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Load(const std::filesystem::path &path, std::string *error = nullptr);
    /**
     * @brief Writes the current map to the requested BUILD map file.
     * @param path File path used for this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Save(const std::filesystem::path &path, std::string *error = nullptr);
    bool IsDirty() const noexcept { return dirty_; }
    void MarkModified() noexcept { dirty_ = true; }
    const std::filesystem::path &GetPath() const noexcept { return path_; }

    BuildEngine &Engine() noexcept { return engine_; }
    const BuildEngine &Engine() const noexcept { return engine_; }

    BuildWorld &World() noexcept { return *world_; }
    const BuildWorld &World() const noexcept { return *world_; }
    EditorSelection &Selection() noexcept { return selection_; }
    const EditorSelection &Selection() const noexcept { return selection_; }

    // Undo/redo. BeginEdit() records the current state; call it once before a
    // group of changes (a drag, a property edit, a menu command).
    /**
     * @brief Saves the current map and selection as the starting point for an undoable edit.
     */

    void BeginEdit();
    // Drops the step recorded by the last BeginEdit() when the edit failed
    // without changing anything.
    /**
     * @brief Drops the pending undo step when an edit did not change the map.
     */

    void DiscardEdit();
    bool CanUndo() const noexcept { return !undo_.empty(); }
    bool CanRedo() const noexcept { return !redo_.empty(); }
    /**
     * @brief Restores the previous map snapshot and saves the current state for redo.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Undo();
    /**
     * @brief Reapplies the last edit that was undone.
     * @return true when the operation succeeds; otherwise false.
     */

    bool Redo();

    // Picking. Radius is in map units. Each returns -1 when nothing is close.
    /**
     * @brief Finds the nearest map vertex within the supplied screen-space pick radius.
     */

    std::int32_t PickVertex(double x, double y, double radius) const;
    /**
     * @brief Finds the nearest wall within the supplied screen-space pick radius.
     */

    std::int32_t PickWall(double x, double y, double radius) const;
    /**
     * @brief Finds the nearest sprite within the supplied screen-space pick radius.
     */

    std::int32_t PickSprite(double x, double y, double radius) const;
    /**
     * @brief Finds the sector that contains the supplied map coordinate.
     */

    std::int32_t PickSector(double x, double y) const;

    // Topology helpers.
    /**
     * @brief Returns the sector whose wall loop contains the requested wall.
     */

    std::int32_t SectorOfWall(std::int32_t wall) const;
    static std::int32_t Snap(std::int32_t value, std::int32_t grid) noexcept;

    // Editing. These do not call BeginEdit(); the caller decides the undo step.
    // Moves every vertex located at the same point as `wall`'s vertex, so
    // neighbouring sectors stay connected.
    /**
     * @brief Moves a wall vertex and keeps connected walls joined.
     * @return true when the operation succeeds; otherwise false.
     */

    bool MoveVertex(std::int32_t wall, std::int32_t x, std::int32_t y);
    /**
     * @brief Moves a sprite to the supplied map coordinates.
     * @param sprite Sprite being moved or edited.
     * @return true when the operation succeeds; otherwise false.
     */

    bool MoveSprite(std::int32_t sprite, std::int32_t x, std::int32_t y);
    // Inserts a vertex on `wall` (and on the wall it is joined to).
    /**
     * @brief Splits a wall at the supplied point and updates the connected wall indexes.
     */

    std::int32_t SplitWall(std::int32_t wall, std::int32_t x, std::int32_t y);
    // Appends a sector bounded by `loop`. Winding is normalized, and walls that
    // coincide with an existing unlinked wall are joined. Returns -1 on failure.
    /**
     * @brief Creates a sector from the supplied closed vertex loop.
     * @param error Receives a readable explanation if the operation fails.
     */

    std::int32_t AddSector(const std::vector<EditorPoint> &loop, std::int32_t ceilingZ,
                           std::int32_t floorZ, std::int16_t ceilingTexture,
                           std::int16_t floorTexture, std::int16_t wallTexture,
                           std::string *error = nullptr);
    // Removes a sector, its walls and its sprites; neighbours become solid.
    /**
     * @brief Removes a sector and repairs the remaining wall and sector references.
     * @param sector Index of the map sector for this position.
     * @return true when the operation succeeds; otherwise false.
     */

    bool DeleteSector(std::int32_t sector);
    /**
     * @brief Adds a sprite to the map at the supplied position and tile.
     */

    std::int32_t AddSprite(std::int32_t x, std::int32_t y, std::int16_t texture);
    /**
     * @brief Removes a sprite from the map.
     * @param sprite Sprite being moved or edited.
     * @return true when the operation succeeds; otherwise false.
     */

    bool DeleteSprite(std::int32_t sprite);
    // Joins unlinked walls that coincide with a wall of another sector.
    /**
     * @brief Links matching wall edges so the editor map has connected portals.
     */

    std::int32_t LinkCoincidentWalls();
    /**
     * @brief Sets the map's player start position and facing angle.
     * @param angle Direction in Build's angle units.
     */

    void SetPlayerStart(std::int32_t x, std::int32_t y, std::int32_t angle);

    // Structural consistency check. Empty result means the map is sound.
    /**
     * @brief Checks the map for invalid wall links, sector loops and sprite references.
     */

    std::vector<std::string> Validate() const;

private:
    struct Snapshot
    {
        std::vector<BuildSector> sectors;
        std::vector<BuildWall> walls;
        std::vector<BuildSprite> sprites;
        BuildCamera camera;
    };

    Snapshot Capture() const;
    void Restore(const Snapshot &snapshot);
    void ShiftWallIndices(std::int32_t from, std::int32_t delta);
    std::int32_t InsertWallAfter(std::int32_t wall);
    void ClampSelection();

    BuildEngine &engine_;
    BuildWorld *world_ = nullptr;
    EditorSelection selection_;
    std::filesystem::path path_;
    bool dirty_ = false;
    std::vector<Snapshot> undo_;
    std::vector<Snapshot> redo_;
};
