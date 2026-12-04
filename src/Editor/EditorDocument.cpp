/**
 * @file EditorDocument.cpp
 * @brief Stores the editable map and handles map loading, saving and change tracking.
 */
#include "EditorDocument.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <limits>
#include <map>

static constexpr std::size_t MaximumUndoSteps = 200;
static constexpr std::int32_t CoordinateLimit = 1 << 19;
static constexpr std::size_t MaximumValidationMessages = 100;
static constexpr double BoundarySpriteTolerance = 256.0;

/**
 * @brief Handles loop area2 for this part of NeoBuild.
 * @param loop The loop value used by this operation.
 * @return The loop area2 value.
 */
static std::int64_t LoopArea2(const std::vector<EditorPoint> &loop)
{
    std::int64_t area = 0;
    for (std::size_t i = 0; i < loop.size(); ++i)
    {
        const EditorPoint &a = loop[i];
        const EditorPoint &b = loop[(i + 1) % loop.size()];
        area += static_cast<std::int64_t>(a.x) * b.y - static_cast<std::int64_t>(b.x) * a.y;
    }
    return area;
}

/**
 * @brief Handles cross for this part of NeoBuild.
 * @param o The o value used by this operation.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The cross value.
 */
static std::int64_t Cross(const EditorPoint &o, const EditorPoint &a, const EditorPoint &b)
{
    return static_cast<std::int64_t>(a.x - o.x) * (b.y - o.y) - static_cast<std::int64_t>(a.y - o.y) * (b.x - o.x);
}

/**
 * @brief Handles sign for this part of NeoBuild.
 * @param value Value to set or check.
 * @return The sign value.
 */
static int Sign(std::int64_t value) { return value > 0 ? 1 : (value < 0 ? -1 : 0); }

/**
 * @brief Handles on segment for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param p The p value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool OnSegment(const EditorPoint &a, const EditorPoint &b, const EditorPoint &p)
{
    return std::min(a.x, b.x) <= p.x && p.x <= std::max(a.x, b.x) &&
           std::min(a.y, b.y) <= p.y && p.y <= std::max(a.y, b.y);
}

// True when the segments cross or touch anywhere.
/**
 * @brief Handles segments intersect for this part of NeoBuild.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param c The c value used by this operation.
 * @param d The d value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool SegmentsIntersect(const EditorPoint &a, const EditorPoint &b, const EditorPoint &c, const EditorPoint &d)
{
    const int d1 = Sign(Cross(a, b, c));
    const int d2 = Sign(Cross(a, b, d));
    const int d3 = Sign(Cross(c, d, a));
    const int d4 = Sign(Cross(c, d, b));
    if (d1 * d2 < 0 && d3 * d4 < 0) return true;
    if (d1 == 0 && OnSegment(a, b, c)) return true;
    if (d2 == 0 && OnSegment(a, b, d)) return true;
    if (d3 == 0 && OnSegment(c, d, a)) return true;
    if (d4 == 0 && OnSegment(c, d, b)) return true;
    return false;
}

/**
 * @brief Handles distance to segment squared for this part of NeoBuild.
 * @param px The px value used by this operation.
 * @param py The py value used by this operation.
 * @param ax The ax value used by this operation.
 * @param ay The ay value used by this operation.
 * @param bx The bx value used by this operation.
 * @param by The by value used by this operation.
 * @return The distance to segment squared value.
 */
static double DistanceToSegmentSquared(double px, double py, double ax, double ay, double bx, double by)
{
    const double dx = bx - ax;
    const double dy = by - ay;
    const double lengthSquared = dx * dx + dy * dy;
    double t = lengthSquared > 0.0 ? ((px - ax) * dx + (py - ay) * dy) / lengthSquared : 0.0;
    t = std::clamp(t, 0.0, 1.0);
    const double cx = ax + t * dx - px;
    const double cy = ay + t * dy - py;
    return cx * cx + cy * cy;
}

EditorDocument::EditorDocument(BuildEngine &engine)
    /**
     * @brief Handles engine_ for this part of NeoBuild.
     * @param engine The engine value used by this operation.
     * @return The engine_ value.
     */
    : engine_(engine), world_(&engine.GetWorld())
{
}

void EditorDocument::New()
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world_->sectors.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world_->walls.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world_->sprites.clear();
    world_->camera.position = {0.0, 0.0, 0.0};
    world_->camera.angle = 0;
    world_->camera.sector = -1;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    world_->mapName.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    undo_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    redo_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    path_.clear();
    dirty_ = false;
}

bool EditorDocument::Load(const std::filesystem::path &path, std::string *error)
{
    BuildMapManager *maps = engine_.GetExports().maps;
    if (!maps || !maps->Load(path))
    {
        if (error) *error = "Unable to load map: " + path.string();
        return false;
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    undo_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    redo_.clear();
    path_ = path;
    dirty_ = false;
    return true;
}

bool EditorDocument::Save(const std::filesystem::path &path, std::string *error)
{
    BuildMapManager *maps = engine_.GetExports().maps;
    BuildGeometry *geometry = engine_.GetExports().geometry;
    if (!maps)
    {
        if (error) *error = "Map manager is unavailable";
        return false;
    }
    if (geometry)
    {
        const BuildVector2 start{world_->camera.position.x, world_->camera.position.y};
        world_->camera.sector = geometry->FindSector(start, world_->camera.sector);
    }
    if (!maps->Save(path))
    {
        if (error) *error = "Unable to save map: " + path.string();
        return false;
    }
    path_ = path;
    dirty_ = false;
    return true;
}

EditorDocument::Snapshot EditorDocument::Capture() const
{
    Snapshot snapshot;
    snapshot.sectors = world_->sectors;
    snapshot.walls = world_->walls;
    snapshot.sprites = world_->sprites;
    snapshot.camera = world_->camera;
    return snapshot;
}

void EditorDocument::Restore(const Snapshot &snapshot)
{
    world_->sectors = snapshot.sectors;
    world_->walls = snapshot.walls;
    world_->sprites = snapshot.sprites;
    world_->camera = snapshot.camera;
    /**
     * @brief Handles clamp selection for this part of NeoBuild.
     * @return The clamp selection value.
     */
    ClampSelection();
}

void EditorDocument::ClampSelection()
{
    const std::int32_t wallCount = static_cast<std::int32_t>(world_->walls.size());
    const std::int32_t spriteCount = static_cast<std::int32_t>(world_->sprites.size());
    const std::int32_t sectorCount = static_cast<std::int32_t>(world_->sectors.size());
    for (auto it = selection_.vertices.begin(); it != selection_.vertices.end();)
        it = (*it >= wallCount) ? selection_.vertices.erase(it) : std::next(it);
    for (auto it = selection_.sprites.begin(); it != selection_.sprites.end();)
        it = (*it >= spriteCount) ? selection_.sprites.erase(it) : std::next(it);
    if (selection_.wall >= wallCount) selection_.wall = -1;
    if (selection_.sector >= sectorCount) selection_.sector = -1;
}

void EditorDocument::BeginEdit()
{
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    undo_.push_back(Capture());
    if (undo_.size() > MaximumUndoSteps) undo_.erase(undo_.begin());
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    redo_.clear();
    dirty_ = true;
}

void EditorDocument::DiscardEdit()
{
    if (!undo_.empty()) undo_.pop_back();
}

bool EditorDocument::Undo()
{
    if (undo_.empty()) return false;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    redo_.push_back(Capture());
    /**
     * @brief Handles restore for this part of NeoBuild.
     * @return The restore value.
     */
    Restore(undo_.back());
    /**
     * @brief Handles pop_back for this part of NeoBuild.
     * @return The pop_back value.
     */
    undo_.pop_back();
    dirty_ = true;
    return true;
}

bool EditorDocument::Redo()
{
    if (redo_.empty()) return false;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    undo_.push_back(Capture());
    /**
     * @brief Handles restore for this part of NeoBuild.
     * @return The restore value.
     */
    Restore(redo_.back());
    /**
     * @brief Handles pop_back for this part of NeoBuild.
     * @return The pop_back value.
     */
    redo_.pop_back();
    dirty_ = true;
    return true;
}

std::int32_t EditorDocument::PickVertex(double x, double y, double radius) const
{
    std::int32_t best = -1;
    double bestDistance = radius * radius;
    for (std::size_t i = 0; i < world_->walls.size(); ++i)
    {
        const double dx = world_->walls[i].x - x;
        const double dy = world_->walls[i].y - y;
        const double distance = dx * dx + dy * dy;
        if (distance <= bestDistance)
        {
            bestDistance = distance;
            best = static_cast<std::int32_t>(i);
        }
    }
    return best;
}

std::int32_t EditorDocument::PickWall(double x, double y, double radius) const
{
    std::int32_t best = -1;
    double bestDistance = radius * radius;
    for (std::size_t i = 0; i < world_->walls.size(); ++i)
    {
        const BuildWall &a = world_->walls[i];
        if (a.point2 >= world_->walls.size()) continue;
        const BuildWall &b = world_->walls[a.point2];
        const double distance = DistanceToSegmentSquared(x, y, a.x, a.y, b.x, b.y);
        if (distance <= bestDistance)
        {
            bestDistance = distance;
            best = static_cast<std::int32_t>(i);
        }
    }
    return best;
}

std::int32_t EditorDocument::PickSprite(double x, double y, double radius) const
{
    std::int32_t best = -1;
    double bestDistance = radius * radius;
    for (std::size_t i = 0; i < world_->sprites.size(); ++i)
    {
        const double dx = world_->sprites[i].position.x - x;
        const double dy = world_->sprites[i].position.y - y;
        const double distance = dx * dx + dy * dy;
        if (distance <= bestDistance)
        {
            bestDistance = distance;
            best = static_cast<std::int32_t>(i);
        }
    }
    return best;
}

std::int32_t EditorDocument::PickSector(double x, double y) const
{
    BuildGeometry *geometry = engine_.GetExports().geometry;
    if (!geometry) return -1;
    std::int32_t best = -1;
    double bestArea = 0.0;
    for (std::size_t s = 0; s < world_->sectors.size(); ++s)
    {
        if (!geometry->IsInsideSector(static_cast<std::int32_t>(s), {x, y})) continue;
        // Prefer the innermost of overlapping sectors.
        const BuildSector &sector = world_->sectors[s];
        double area = 0.0;
        for (std::uint32_t i = 0; i < sector.wallCount; ++i)
        {
            const BuildWall &a = world_->walls[sector.firstWall + i];
            const BuildWall &b = world_->walls[a.point2];
            area += static_cast<double>(a.x) * b.y - static_cast<double>(b.x) * a.y;
        }
        area = std::fabs(area);
        if (best < 0 || area < bestArea)
        {
            best = static_cast<std::int32_t>(s);
            bestArea = area;
        }
    }
    return best;
}

std::int32_t EditorDocument::SectorOfWall(std::int32_t wall) const
{
    if (wall < 0) return -1;
    for (std::size_t s = 0; s < world_->sectors.size(); ++s)
    {
        const BuildSector &sector = world_->sectors[s];
        if (static_cast<std::uint32_t>(wall) >= sector.firstWall &&
            static_cast<std::uint32_t>(wall) < sector.firstWall + sector.wallCount)
            return static_cast<std::int32_t>(s);
    }
    return -1;
}

std::int32_t EditorDocument::Snap(std::int32_t value, std::int32_t grid) noexcept
{
    if (grid <= 1) return value;
    const std::int64_t shifted = static_cast<std::int64_t>(value) + grid / 2;
    std::int64_t quotient = shifted / grid;
    if (shifted < 0 && shifted % grid != 0) --quotient;
    return static_cast<std::int32_t>(quotient * grid);
}

bool EditorDocument::MoveVertex(std::int32_t wall, std::int32_t x, std::int32_t y)
{
    if (wall < 0 || static_cast<std::size_t>(wall) >= world_->walls.size()) return false;
    x = std::clamp(x, -CoordinateLimit, CoordinateLimit);
    y = std::clamp(y, -CoordinateLimit, CoordinateLimit);
    const std::int32_t oldX = world_->walls[static_cast<std::size_t>(wall)].x;
    const std::int32_t oldY = world_->walls[static_cast<std::size_t>(wall)].y;
    if (oldX == x && oldY == y) return false;
    for (BuildWall &w : world_->walls)
    {
        if (w.x == oldX && w.y == oldY)
        {
            w.x = x;
            w.y = y;
        }
    }
    return true;
}

bool EditorDocument::MoveSprite(std::int32_t sprite, std::int32_t x, std::int32_t y)
{
    if (sprite < 0 || static_cast<std::size_t>(sprite) >= world_->sprites.size()) return false;
    BuildSprite &s = world_->sprites[static_cast<std::size_t>(sprite)];
    BuildGeometry *geometry = engine_.GetExports().geometry;
    std::int32_t sector = s.sector;
    if (geometry)
    {
        sector = geometry->FindSector({static_cast<double>(x), static_cast<double>(y)}, s.sector);
        if (sector < 0) return false; // a sprite may not leave the map
    }
    if (static_cast<std::int32_t>(s.position.x) == x && static_cast<std::int32_t>(s.position.y) == y) return false;
    s.position.x = x;
    s.position.y = y;
    s.sector = static_cast<std::int16_t>(sector);
    return true;
}

void EditorDocument::ShiftWallIndices(std::int32_t from, std::int32_t delta)
{
    for (BuildWall &w : world_->walls)
    {
        if (static_cast<std::int32_t>(w.point2) >= from) w.point2 = static_cast<std::uint32_t>(static_cast<std::int32_t>(w.point2) + delta);
        if (w.nextWall >= from) w.nextWall += delta;
    }
    for (BuildSector &s : world_->sectors)
    {
        if (static_cast<std::int32_t>(s.firstWall) >= from)
            s.firstWall = static_cast<std::uint32_t>(static_cast<std::int32_t>(s.firstWall) + delta);
    }
}

std::int32_t EditorDocument::InsertWallAfter(std::int32_t wall)
{
    const std::int32_t sector = SectorOfWall(wall);
    if (sector < 0 || world_->walls.size() >= BuildMaxWalls) return -1;
    const std::int32_t at = wall + 1;
    /**
     * @brief Handles shift wall indices for this part of NeoBuild.
     * @param at The at value used by this operation.
     * @return The shift wall indices value.
     */
    ShiftWallIndices(at, 1);
    BuildWall copy = world_->walls[static_cast<std::size_t>(wall)];
    /**
     * @brief Handles insert for this part of NeoBuild.
     * @param copy The copy value used by this operation.
     * @return The insert value.
     */
    world_->walls.insert(world_->walls.begin() + at, copy);
    world_->walls[static_cast<std::size_t>(wall)].point2 = static_cast<std::uint32_t>(at);
    world_->sectors[static_cast<std::size_t>(sector)].wallCount += 1;
    return at;
}

std::int32_t EditorDocument::SplitWall(std::int32_t wall, std::int32_t x, std::int32_t y)
{
    if (wall < 0 || static_cast<std::size_t>(wall) >= world_->walls.size()) return -1;
    {
        const BuildWall &a = world_->walls[static_cast<std::size_t>(wall)];
        const BuildWall &b = world_->walls[a.point2];
        if ((a.x == x && a.y == y) || (b.x == x && b.y == y)) return -1;
    }
    const std::int32_t neighbor = world_->walls[static_cast<std::size_t>(wall)].nextWall;
    const std::size_t needed = neighbor >= 0 ? 2 : 1;
    if (world_->walls.size() + needed > BuildMaxWalls) return -1;

    std::int32_t w = wall;
    std::int32_t first = InsertWallAfter(w);
    if (first < 0) return -1;
    world_->walls[static_cast<std::size_t>(first)].x = x;
    world_->walls[static_cast<std::size_t>(first)].y = y;
    world_->walls[static_cast<std::size_t>(first)].nextWall = -1;
    world_->walls[static_cast<std::size_t>(w)].nextWall = -1;

    if (neighbor >= 0)
    {
        std::int32_t n = neighbor >= first ? neighbor + 1 : neighbor;
        const std::int32_t second = InsertWallAfter(n);
        if (second < 0) return -1;
        world_->walls[static_cast<std::size_t>(second)].x = x;
        world_->walls[static_cast<std::size_t>(second)].y = y;
        world_->walls[static_cast<std::size_t>(second)].nextWall = -1;
        world_->walls[static_cast<std::size_t>(n)].nextWall = -1;
        if (w >= second) ++w;
        if (first >= second) ++first;
        // w: A->P pairs with second: P->A; first: P->B pairs with n: B->P.
        world_->walls[static_cast<std::size_t>(w)].nextWall = second;
        world_->walls[static_cast<std::size_t>(second)].nextWall = w;
        world_->walls[static_cast<std::size_t>(first)].nextWall = n;
        world_->walls[static_cast<std::size_t>(n)].nextWall = first;
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    return first;
}

std::int32_t EditorDocument::LinkCoincidentWalls()
{
    std::map<std::array<std::int32_t, 4>, std::int32_t> open;
    for (std::size_t i = 0; i < world_->walls.size(); ++i)
    {
        const BuildWall &a = world_->walls[i];
        if (a.nextWall >= 0 || a.point2 >= world_->walls.size()) continue;
        const BuildWall &b = world_->walls[a.point2];
        /**
         * @brief Handles emplace for this part of NeoBuild.
         * @return The emplace value.
         */
        open.emplace(std::array<std::int32_t, 4>{a.x, a.y, b.x, b.y}, static_cast<std::int32_t>(i));
    }
    std::int32_t links = 0;
    for (std::size_t i = 0; i < world_->walls.size(); ++i)
    {
        BuildWall &a = world_->walls[i];
        if (a.nextWall >= 0 || a.point2 >= world_->walls.size()) continue;
        const BuildWall &b = world_->walls[a.point2];
        const auto found = open.find({b.x, b.y, a.x, a.y});
        if (found == open.end()) continue;
        const std::int32_t other = found->second;
        if (other == static_cast<std::int32_t>(i)) continue;
        BuildWall &o = world_->walls[static_cast<std::size_t>(other)];
        if (o.nextWall >= 0) continue;
        const std::int32_t sa = SectorOfWall(static_cast<std::int32_t>(i));
        const std::int32_t so = SectorOfWall(other);
        if (sa < 0 || so < 0 || sa == so) continue;
        a.nextWall = other;
        a.nextSector = so;
        o.nextWall = static_cast<std::int32_t>(i);
        o.nextSector = sa;
        ++links;
    }
    return links;
}

std::int32_t EditorDocument::AddSector(const std::vector<EditorPoint> &input, std::int32_t ceilingZ,
                                       std::int32_t floorZ, std::int16_t ceilingTexture,
                                       std::int16_t floorTexture, std::int16_t wallTexture,
                                       std::string *error)
{
    auto fail = [error](const char *message) -> std::int32_t
    {
        if (error) *error = message;
        return -1;
    };

    std::vector<EditorPoint> loop;
    for (const EditorPoint &p : input)
    {
        if (!loop.empty() && loop.back().x == p.x && loop.back().y == p.y) continue;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param p The p value used by this operation.
         * @return The push_back value.
         */
        loop.push_back(p);
    }
    while (loop.size() > 1 && loop.front().x == loop.back().x && loop.front().y == loop.back().y) loop.pop_back();

    if (loop.size() < 3) return fail("A sector needs at least three distinct points");
    if (world_->sectors.size() >= BuildMaxSectors) return fail("Sector limit reached");
    if (world_->walls.size() + loop.size() > BuildMaxWalls) return fail("Wall limit reached");
    if (ceilingZ >= floorZ) return fail("The ceiling must be above the floor");
    for (const EditorPoint &p : loop)
        if (std::abs(p.x) > CoordinateLimit || std::abs(p.y) > CoordinateLimit) return fail("Point is outside the map bounds");

    const std::int64_t area = LoopArea2(loop);
    if (area == 0) return fail("The sector has no area");
    for (std::size_t i = 0; i < loop.size(); ++i)
    {
        const std::size_t i2 = (i + 1) % loop.size();
        for (std::size_t j = i + 1; j < loop.size(); ++j)
        {
            const std::size_t j2 = (j + 1) % loop.size();
            if (j == i2 || j2 == i) continue; // adjacent edges share an endpoint by construction
            if (SegmentsIntersect(loop[i], loop[i2], loop[j], loop[j2])) return fail("The sector outline crosses itself");
        }
    }
    // Build stores outer loops clockwise on screen, which is a positive area here.
    if (area < 0) std::reverse(loop.begin(), loop.end());

    BuildSector sector;
    sector.firstWall = static_cast<std::uint32_t>(world_->walls.size());
    sector.wallCount = static_cast<std::uint32_t>(loop.size());
    sector.ceilingZ = ceilingZ;
    sector.floorZ = floorZ;
    sector.ceilingTexture = ceilingTexture;
    sector.floorTexture = floorTexture;

    for (std::size_t i = 0; i < loop.size(); ++i)
    {
        BuildWall wall;
        wall.x = loop[i].x;
        wall.y = loop[i].y;
        wall.point2 = sector.firstWall + static_cast<std::uint32_t>((i + 1) % loop.size());
        wall.texture = wallTexture;
        wall.overTexture = wallTexture;
        wall.xRepeat = 8;
        wall.yRepeat = 8;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @param wall The wall value used by this operation.
         * @return The push_back value.
         */
        world_->walls.push_back(wall);
    }
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param sector The sector value used by this operation.
     * @return The push_back value.
     */
    world_->sectors.push_back(sector);
    const std::int32_t index = static_cast<std::int32_t>(world_->sectors.size() - 1);
    /**
     * @brief Handles link coincident walls for this part of NeoBuild.
     * @return The link coincident walls value.
     */
    LinkCoincidentWalls();

    if (world_->camera.sector < 0 && world_->sectors.size() == 1)
    {
        const BuildWall &w0 = world_->walls[sector.firstWall];
        world_->camera.position = {static_cast<double>(w0.x), static_cast<double>(w0.y), static_cast<double>(floorZ - 8192)};
        world_->camera.sector = index;
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    selection_.sector = index;
    return index;
}

bool EditorDocument::DeleteSector(std::int32_t sectorIndex)
{
    if (sectorIndex < 0 || static_cast<std::size_t>(sectorIndex) >= world_->sectors.size()) return false;
    const BuildSector removed = world_->sectors[static_cast<std::size_t>(sectorIndex)];
    const std::int32_t first = static_cast<std::int32_t>(removed.firstWall);
    const std::int32_t count = static_cast<std::int32_t>(removed.wallCount);
    const std::int32_t end = first + count;

    for (std::int32_t w = first; w < end; ++w)
    {
        const std::int32_t other = world_->walls[static_cast<std::size_t>(w)].nextWall;
        if (other >= 0 && (other < first || other >= end))
        {
            world_->walls[static_cast<std::size_t>(other)].nextWall = -1;
            world_->walls[static_cast<std::size_t>(other)].nextSector = -1;
        }
    }

    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param end The end value used by this operation.
     * @return The erase value.
     */
    world_->walls.erase(world_->walls.begin() + first, world_->walls.begin() + end);
    const auto remap = [first, end, count](std::int32_t index) -> std::int32_t
    {
        if (index < 0) return index;
        if (index >= end) return index - count;
        if (index >= first) return -1;
        return index;
    };
    for (BuildWall &w : world_->walls)
    {
        w.point2 = static_cast<std::uint32_t>(std::max(0, remap(static_cast<std::int32_t>(w.point2))));
        w.nextWall = remap(w.nextWall);
        if (w.nextSector == sectorIndex) w.nextSector = -1;
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param sectorIndex The sector index value used by this operation.
         * @return The if value.
         */
        else if (w.nextSector > sectorIndex) --w.nextSector;
        if (w.nextWall < 0) w.nextSector = -1;
    }

    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param sectorIndex The sector index value used by this operation.
     * @return The erase value.
     */
    world_->sectors.erase(world_->sectors.begin() + sectorIndex);
    for (BuildSector &s : world_->sectors)
        if (static_cast<std::int32_t>(s.firstWall) >= end) s.firstWall -= static_cast<std::uint32_t>(count);

    for (std::size_t i = world_->sprites.size(); i-- > 0;)
    {
        BuildSprite &sprite = world_->sprites[i];
        if (sprite.sector == sectorIndex) world_->sprites.erase(world_->sprites.begin() + static_cast<std::ptrdiff_t>(i));
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param sectorIndex The sector index value used by this operation.
         * @return The if value.
         */
        else if (sprite.sector > sectorIndex) --sprite.sector;
    }
    if (world_->camera.sector == sectorIndex) world_->camera.sector = -1;
    /**
     * @brief Handles if for this part of NeoBuild.
     * @param sectorIndex The sector index value used by this operation.
     * @return The if value.
     */
    else if (world_->camera.sector > sectorIndex) --world_->camera.sector;

    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    return true;
}

std::int32_t EditorDocument::AddSprite(std::int32_t x, std::int32_t y, std::int16_t texture)
{
    if (world_->sprites.size() >= BuildMaxSprites) return -1;
    BuildGeometry *geometry = engine_.GetExports().geometry;
    if (!geometry) return -1;
    const std::int32_t sector = geometry->FindSector({static_cast<double>(x), static_cast<double>(y)}, -1);
    if (sector < 0) return -1;

    BuildSprite sprite;
    sprite.position = {static_cast<double>(x), static_cast<double>(y),
                       static_cast<double>(world_->sectors[static_cast<std::size_t>(sector)].floorZ)};
    sprite.sector = static_cast<std::int16_t>(sector);
    sprite.status = 0;
    sprite.texture = texture;
    sprite.xRepeat = 64;
    sprite.yRepeat = 64;
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param sprite The sprite value used by this operation.
     * @return The push_back value.
     */
    world_->sprites.push_back(sprite);
    const std::int32_t index = static_cast<std::int32_t>(world_->sprites.size() - 1);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    /**
     * @brief Handles insert for this part of NeoBuild.
     * @param index Index of the item to read or update.
     * @return The insert value.
     */
    selection_.sprites.insert(index);
    return index;
}

bool EditorDocument::DeleteSprite(std::int32_t sprite)
{
    if (sprite < 0 || static_cast<std::size_t>(sprite) >= world_->sprites.size()) return false;
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param sprite The sprite value used by this operation.
     * @return The erase value.
     */
    world_->sprites.erase(world_->sprites.begin() + sprite);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    selection_.Clear();
    return true;
}

void EditorDocument::SetPlayerStart(std::int32_t x, std::int32_t y, std::int32_t angle)
{
    BuildGeometry *geometry = engine_.GetExports().geometry;
    BuildCamera &camera = world_->camera;
    camera.position.x = x;
    camera.position.y = y;
    camera.angle = angle & 2047;
    camera.sector = geometry ? geometry->FindSector({static_cast<double>(x), static_cast<double>(y)}, camera.sector) : -1;
    if (camera.sector >= 0)
    {
        const BuildSector &sector = world_->sectors[static_cast<std::size_t>(camera.sector)];
        if (camera.position.z < sector.ceilingZ || camera.position.z > sector.floorZ)
            camera.position.z = static_cast<double>(sector.floorZ) - 8192.0;
    }
}

std::vector<std::string> EditorDocument::Validate() const
{
    std::vector<std::string> problems;
    auto report = [&problems](const std::string &message)
    {
        if (problems.size() < MaximumValidationMessages) problems.push_back(message);
    };

    if (!world_->IsValid())
    {
        /**
         * @brief Handles report for this part of NeoBuild.
         * @return The report value.
         */
        report("Wall or sector indices are out of range; the map cannot be checked further");
        return problems;
    }
    if (world_->sectors.size() > BuildMaxSectors) report("Too many sectors");
    if (world_->walls.size() > BuildMaxWalls) report("Too many walls");
    if (world_->sprites.size() > BuildMaxSprites) report("Too many sprites");

    BuildGeometry *geometry = engine_.GetExports().geometry;
    /**
     * @brief Handles owner for this part of NeoBuild.
     * @return The owner value.
     */
    std::vector<std::int32_t> owner(world_->walls.size(), -1);
    for (std::size_t s = 0; s < world_->sectors.size(); ++s)
    {
        const BuildSector &sector = world_->sectors[s];
        const std::string name = "Sector " + std::to_string(s);
        if (sector.wallCount < 3) report(name + " has fewer than three walls");
        if (sector.ceilingZ > sector.floorZ) report(name + " has its ceiling below its floor");
        for (std::uint32_t i = 0; i < sector.wallCount; ++i)
        {
            std::int32_t &o = owner[sector.firstWall + i];
            if (o >= 0) report("Wall " + std::to_string(sector.firstWall + i) + " belongs to sectors " + std::to_string(o) + " and " + std::to_string(s));
            o = static_cast<std::int32_t>(s);
        }

        /**
         * @brief Handles visited for this part of NeoBuild.
         * @param wallCount The wall count value used by this operation.
         * @param false The false value used by this operation.
         * @return true when the operation succeeds; otherwise false.
         */
        std::vector<bool> visited(sector.wallCount, false);
        for (std::uint32_t i = 0; i < sector.wallCount; ++i)
        {
            if (visited[i]) continue;
            std::uint32_t current = sector.firstWall + i;
            std::uint32_t length = 0;
            bool closed = false;
            while (current >= sector.firstWall && current < sector.firstWall + sector.wallCount && !visited[current - sector.firstWall])
            {
                visited[current - sector.firstWall] = true;
                ++length;
                current = world_->walls[current].point2;
                if (current == sector.firstWall + i) { closed = true; break; }
            }
            if (!closed) report(name + " has an unclosed wall loop starting at wall " + std::to_string(sector.firstWall + i));
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            else if (length < 3) report(name + " has a loop with fewer than three walls");
        }
    }

    for (std::size_t w = 0; w < world_->walls.size(); ++w)
    {
        const BuildWall &wall = world_->walls[w];
        const std::string name = "Wall " + std::to_string(w);
        if (owner[w] < 0) report(name + " does not belong to any sector");
        if (wall.nextWall < 0)
        {
            if (wall.nextSector >= 0) report(name + " names a neighbouring sector but has no linked wall");
            continue;
        }
        if (static_cast<std::size_t>(wall.nextWall) >= world_->walls.size())
        {
            /**
             * @brief Handles report for this part of NeoBuild.
             * @return The report value.
             */
            report(name + " links to a wall that does not exist");
            continue;
        }
        const BuildWall &other = world_->walls[static_cast<std::size_t>(wall.nextWall)];
        if (other.nextWall != static_cast<std::int32_t>(w)) report(name + " is linked one way only");
        if (wall.nextSector != owner[static_cast<std::size_t>(wall.nextWall)]) report(name + " names the wrong neighbouring sector");
        const BuildWall &b = world_->walls[wall.point2];
        const BuildWall &ob = world_->walls[other.point2];
        if (wall.x != ob.x || wall.y != ob.y || b.x != other.x || b.y != other.y)
            /**
             * @brief Handles report for this part of NeoBuild.
             * @return The report value.
             */
            report(name + " and its linked wall do not share the same endpoints");
    }

    for (std::size_t i = 0; i < world_->sprites.size(); ++i)
    {
        const BuildSprite &sprite = world_->sprites[i];
        const std::string name = "Sprite " + std::to_string(i);
        if (sprite.sector < 0) { report(name + " is not inside a sector"); continue; }
        if (geometry && !geometry->IsInsideSector(sprite.sector, {sprite.position.x, sprite.position.y}))
        {
            // Wall and floor sprites legitimately sit on a sector's boundary, so
            // only a sprite clearly away from its sector is reported.
            const BuildSector &home = world_->sectors[static_cast<std::size_t>(sprite.sector)];
            double nearest = std::numeric_limits<double>::max();
            for (std::uint32_t k = 0; k < home.wallCount; ++k)
            {
                const BuildWall &a = world_->walls[home.firstWall + k];
                const BuildWall &b = world_->walls[a.point2];
                nearest = std::min(nearest, DistanceToSegmentSquared(sprite.position.x, sprite.position.y, a.x, a.y, b.x, b.y));
            }
            if (nearest > BoundarySpriteTolerance * BoundarySpriteTolerance)
                /**
                 * @brief Handles report for this part of NeoBuild.
                 * @return The report value.
                 */
                report(name + " lies outside sector " + std::to_string(sprite.sector));
        }
    }

    const BuildCamera &camera = world_->camera;
    if (!world_->sectors.empty() && (camera.sector < 0 || static_cast<std::size_t>(camera.sector) >= world_->sectors.size()))
        /**
         * @brief Handles report for this part of NeoBuild.
         * @return The report value.
         */
        report("The player start is not inside a sector");
    return problems;
}
