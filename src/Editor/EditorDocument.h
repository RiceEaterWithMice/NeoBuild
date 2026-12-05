#pragma once

#include <Core/BuildEngine.h>

#include <cstdint>
#include <filesystem>
#include <set>
#include <string>
#include <vector>

struct EditorPoint
{
    std::int32_t x = 0;
    std::int32_t y = 0;
};

// What is currently selected. Vertices are identified by the wall that starts
// at them. A sector, a wall and any number of vertices/sprites can be selected.
struct EditorSelection
{
    enum class Surface
    {
        None,
        Floor,
        Ceiling
    };

    std::set<std::int32_t> vertices;
    std::set<std::int32_t> sprites;
    std::int32_t wall = -1;
    std::int32_t sector = -1;
    Surface surface = Surface::None;

    bool Empty() const noexcept
    {
        return vertices.empty() && sprites.empty() && wall < 0 &&
            sector < 0 && surface == Surface::None;
    }
    void Clear() noexcept
    {
        vertices.clear();
        sprites.clear();
        wall = -1;
        sector = -1;
        surface = Surface::None;
    }
};

// Map editing logic on top of BuildWorld. Contains no UI or platform code so it
// can be driven from tests. Every mutating call that changes geometry or
// properties is undoable; BeginEdit() marks the start of one undo step.
class EditorDocument
{
public:
    explicit EditorDocument(BuildEngine &engine);

    // File handling.
    void New();
    bool Load(const std::filesystem::path &path, std::string *error = nullptr);
    bool Save(const std::filesystem::path &path, std::string *error = nullptr);
    bool SaveCopy(const std::filesystem::path &path, std::string *error = nullptr);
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
    void BeginEdit();
    // Drops the step recorded by the last BeginEdit() when the edit failed
    // without changing anything.
    void DiscardEdit();
    bool CanUndo() const noexcept { return !undo_.empty(); }
    bool CanRedo() const noexcept { return !redo_.empty(); }
    bool Undo();
    bool Redo();

    // Picking. Radius is in map units. Each returns -1 when nothing is close.
    std::int32_t PickVertex(double x, double y, double radius) const;
    std::int32_t PickWall(double x, double y, double radius) const;
    std::int32_t PickSprite(double x, double y, double radius) const;
    std::int32_t PickSector(double x, double y) const;

    // Topology helpers.
    std::int32_t SectorOfWall(std::int32_t wall) const;
    static std::int32_t Snap(std::int32_t value, std::int32_t grid) noexcept;

    // Editing. These do not call BeginEdit(); the caller decides the undo step.
    // Moves every vertex located at the same point as `wall`'s vertex, so
    // neighbouring sectors stay connected.
    bool MoveVertex(std::int32_t wall, std::int32_t x, std::int32_t y);
    bool MoveSprite(std::int32_t sprite, std::int32_t x, std::int32_t y);
    // Inserts a vertex on `wall` (and on the wall it is joined to).
    std::int32_t SplitWall(std::int32_t wall, std::int32_t x, std::int32_t y);
    // Appends a sector bounded by `loop`. Winding is normalized, and walls that
    // coincide with an existing unlinked wall are joined. Returns -1 on failure.
    std::int32_t AddSector(const std::vector<EditorPoint> &loop, std::int32_t ceilingZ,
                           std::int32_t floorZ, std::int16_t ceilingTexture,
                           std::int16_t floorTexture, std::int16_t wallTexture,
                           std::string *error = nullptr);
    // Removes a sector, its walls and its sprites; neighbours become solid.
    bool DeleteSector(std::int32_t sector);
    std::int32_t AddSprite(std::int32_t x, std::int32_t y, std::int16_t texture);
    bool DeleteSprite(std::int32_t sprite);
    // Joins unlinked walls that coincide with a wall of another sector.
    std::int32_t LinkCoincidentWalls();
    void SetPlayerStart(std::int32_t x, std::int32_t y, std::int32_t angle);

    // Structural consistency check. Empty result means the map is sound.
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
