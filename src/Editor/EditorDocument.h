/**
 * @file EditorDocument.h
 * @brief Handles editor document as part of the map editor.
 */
#pragma once

#include <Core/BuildEngine.h>

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

/**
 * @brief Stores the editor point data used by this part of NeoBuild.
 */
struct EditorPoint
{
    std::int32_t x = 0;
    std::int32_t y = 0;
};

// What is currently selected. Vertices are identified by the wall that starts
// at them. A sector, a wall and any number of vertices/sprites can be selected.
/**
 * @brief Stores the editor selection data used by this part of NeoBuild.
 */
struct EditorSelection
{
    std::set<std::int32_t> vertices;
    std::set<std::int32_t> sprites;
    std::int32_t wall = -1;
    std::int32_t sector = -1;

    /**
     * @brief Handles empty for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Empty() const noexcept { return vertices.empty() && sprites.empty() && wall < 0 && sector < 0; }
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept { vertices.clear(); sprites.clear(); wall = -1; sector = -1; }
};

// Map editing logic on top of BuildWorld. Contains no UI or platform code so it
// can be driven from tests. Every mutating call that changes geometry or
// properties is undoable; BeginEdit() marks the start of one undo step.
/**
 * @brief Provides the editor document operations used by this part of NeoBuild.
 */
class EditorDocument
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     * @param engine The engine value used by this operation.
     */
    explicit EditorDocument(BuildEngine &engine);

    // File handling.
    /**
     * @brief Handles new for this object.
     */
    void New();
    /**
     * @brief Handles load for this object.
     * @param path File path used for this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const std::filesystem::path &path, std::string *error = nullptr);
    /**
     * @brief Handles save for this object.
     * @param path File path used for this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Save(const std::filesystem::path &path, std::string *error = nullptr);
    /**
     * @brief Checks whether dirty is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsDirty() const noexcept { return dirty_; }
    /**
     * @brief Handles mark modified for this object.
     */
    void MarkModified() noexcept { dirty_ = true; }
    /**
     * @brief Returns the current path.
     * @return Reference to the current path.
     */
    const std::filesystem::path &GetPath() const noexcept { return path_; }

    /**
     * @brief Handles engine for this object.
     * @return Reference to the current engine.
     */
    BuildEngine &Engine() noexcept { return engine_; }
    /**
     * @brief Handles engine for this object.
     * @return Reference to the current engine.
     */
    const BuildEngine &Engine() const noexcept { return engine_; }

    /**
     * @brief Handles world for this object.
     * @return Reference to the current world.
     */
    BuildWorld &World() noexcept { return *world_; }
    /**
     * @brief Handles world for this object.
     * @return Reference to the current world.
     */
    const BuildWorld &World() const noexcept { return *world_; }
    /**
     * @brief Selects the requested ion.
     * @return Reference to the current selection.
     */
    EditorSelection &Selection() noexcept { return selection_; }
    /**
     * @brief Selects the requested ion.
     * @return Reference to the current selection.
     */
    const EditorSelection &Selection() const noexcept { return selection_; }

    // Undo/redo. BeginEdit() records the current state; call it once before a
    // group of changes (a drag, a property edit, a menu command).
    /**
     * @brief Starts edit.
     */
    void BeginEdit();
    // Drops the step recorded by the last BeginEdit() when the edit failed
    // without changing anything.
    /**
     * @brief Handles discard edit for this object.
     */
    void DiscardEdit();
    /**
     * @brief Checks whether this object can undo.
     * @return true when the condition is met; otherwise false.
     */
    bool CanUndo() const noexcept { return !undo_.empty(); }
    /**
     * @brief Checks whether this object can redo.
     * @return true when the condition is met; otherwise false.
     */
    bool CanRedo() const noexcept { return !redo_.empty(); }
    /**
     * @brief Handles undo for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Undo();
    /**
     * @brief Handles redo for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Redo();

    // Picking. Radius is in map units. Each returns -1 when nothing is close.
    /**
     * @brief Handles pick vertex for this object.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param radius The radius value used by this operation.
     * @return The pick vertex value.
     */
    std::int32_t PickVertex(double x, double y, double radius) const;
    /**
     * @brief Handles pick wall for this object.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param radius The radius value used by this operation.
     * @return The pick wall value.
     */
    std::int32_t PickWall(double x, double y, double radius) const;
    /**
     * @brief Handles pick sprite for this object.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param radius The radius value used by this operation.
     * @return The pick sprite value.
     */
    std::int32_t PickSprite(double x, double y, double radius) const;
    /**
     * @brief Handles pick sector for this object.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The pick sector value.
     */
    std::int32_t PickSector(double x, double y) const;

    // Topology helpers.
    /**
     * @brief Handles sector of wall for this object.
     * @param wall The wall value used by this operation.
     * @return The sector of wall value.
     */
    std::int32_t SectorOfWall(std::int32_t wall) const;
    /**
     * @brief Handles snap for this object.
     * @param value The value value used by this operation.
     * @param grid The grid value used by this operation.
     * @return The snap value.
     */
    static std::int32_t Snap(std::int32_t value, std::int32_t grid) noexcept;

    // Editing. These do not call BeginEdit(); the caller decides the undo step.
    // Moves every vertex located at the same point as `wall`'s vertex, so
    // neighbouring sectors stay connected.
    /**
     * @brief Handles move vertex for this object.
     * @param wall The wall value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool MoveVertex(std::int32_t wall, std::int32_t x, std::int32_t y);
    /**
     * @brief Handles move sprite for this object.
     * @param sprite Sprite being moved or edited.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool MoveSprite(std::int32_t sprite, std::int32_t x, std::int32_t y);
    // Inserts a vertex on `wall` (and on the wall it is joined to).
    /**
     * @brief Handles split wall for this object.
     * @param wall The wall value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The split wall value.
     */
    std::int32_t SplitWall(std::int32_t wall, std::int32_t x, std::int32_t y);
    // Appends a sector bounded by `loop`. Winding is normalized, and walls that
    // coincide with an existing unlinked wall are joined. Returns -1 on failure.
    /**
     * @brief Adds sector to the collection managed by this object.
     * @param loop The loop value used by this operation.
     * @param ceilingZ The ceiling z value used by this operation.
     * @param floorZ The floor z value used by this operation.
     * @param ceilingTexture The ceiling texture value used by this operation.
     * @param floorTexture The floor texture value used by this operation.
     * @param wallTexture The wall texture value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return The add sector value.
     */
    std::int32_t AddSector(const std::vector<EditorPoint> &loop, std::int32_t ceilingZ,
                           std::int32_t floorZ, std::int16_t ceilingTexture,
                           std::int16_t floorTexture, std::int16_t wallTexture,
                           std::string *error = nullptr);
    // Removes a sector, its walls and its sprites; neighbours become solid.
    /**
     * @brief Handles delete sector for this object.
     * @param sector Index of the map sector for this position.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DeleteSector(std::int32_t sector);
    /**
     * @brief Adds sprite to the collection managed by this object.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The add sprite value.
     */
    std::int32_t AddSprite(std::int32_t x, std::int32_t y, std::int16_t texture);
    /**
     * @brief Handles delete sprite for this object.
     * @param sprite Sprite being moved or edited.
     * @return true when the operation succeeds; otherwise false.
     */
    bool DeleteSprite(std::int32_t sprite);
    // Joins unlinked walls that coincide with a wall of another sector.
    /**
     * @brief Handles link coincident walls for this object.
     * @return The link coincident walls value.
     */
    std::int32_t LinkCoincidentWalls();
    /**
     * @brief Sets the player start to the value supplied by the caller.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param angle Direction in Build's angle units.
     */
    void SetPlayerStart(std::int32_t x, std::int32_t y, std::int32_t angle);

    // Structural consistency check. Empty result means the map is sound.
    /**
     * @brief Handles validate for this object.
     * @return The validate value.
     */
    std::vector<std::string> Validate() const;

private:
    /**
     * @brief Stores the snapshot data used by this part of NeoBuild.
     */
    struct Snapshot
    {
        std::vector<BuildSector> sectors;
        std::vector<BuildWall> walls;
        std::vector<BuildSprite> sprites;
        BuildCamera camera;
    };

    /**
     * @brief Handles capture for this object.
     * @return The capture value.
     */
    Snapshot Capture() const;
    /**
     * @brief Handles restore for this object.
     * @param snapshot The snapshot value used by this operation.
     */
    void Restore(const Snapshot &snapshot);
    /**
     * @brief Handles shift wall indices for this object.
     * @param from The from value used by this operation.
     * @param delta The delta value used by this operation.
     */
    void ShiftWallIndices(std::int32_t from, std::int32_t delta);
    /**
     * @brief Handles insert wall after for this object.
     * @param wall The wall value used by this operation.
     * @return The insert wall after value.
     */
    std::int32_t InsertWallAfter(std::int32_t wall);
    /**
     * @brief Handles clamp selection for this object.
     */
    void ClampSelection();

    BuildEngine &engine_;
    BuildWorld *world_ = nullptr;
    EditorSelection selection_;
    std::filesystem::path path_;
    bool dirty_ = false;
    std::vector<Snapshot> undo_;
    std::vector<Snapshot> redo_;
};
