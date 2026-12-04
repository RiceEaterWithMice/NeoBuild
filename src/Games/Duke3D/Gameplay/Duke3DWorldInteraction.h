/**
 * @file Duke3DWorldInteraction.h
 * @brief Handles switches, doors, use actions and other world interactions.
 */
#pragma once

#include <SDK/BuildGame.h>

struct BuildNearTagResult;

#include <cstdint>
#include <vector>

/**
 * @brief Handles switches, doors, use actions and other world interactions.
 */
class Duke3DWorldInteraction final
{
public:
    /**
     * @brief Stores the motion save state data used by this part of NeoBuild.
     */
    struct MotionSaveState
    {
        std::int32_t sector = -1;
        bool ceiling = true;
        double closedPosition = 0.0;
        double openPosition = 0.0;
        double targetPosition = 0.0;
        double speed = 0.0;
    };

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildGameImports &imports);
    /**
     * @brief Releases this object's resources and clears its active state.
     */
    void Shutdown() noexcept;
    /**
     * @brief Handles register rule for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @param moveCeiling The move ceiling value used by this operation.
     * @param openPosition The open position value used by this operation.
     * @param speed The speed value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterRule(std::int16_t lotag, std::int16_t hitag,
                      bool moveCeiling, double openPosition, double speed);
    /**
     * @brief Handles interact for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Interact();
    /**
     * @brief Handles activate by tag for this object.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ActivateByTag(std::int16_t lotag, std::int16_t hitag);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param deltaSeconds Elapsed time in seconds for this update.
     */
    void FixedUpdate(double deltaSeconds);
    /**
     * @brief Checks whether this object has active motion.
     * @return true when the condition is met; otherwise false.
     */
    bool HasActiveMotion() const noexcept;
    /**
     * @brief Handles capture save state for this object.
     * @return The capture save state value.
     */
    std::vector<MotionSaveState> CaptureSaveState() const;
    /**
     * @brief Handles restore save state for this object.
     * @param state Game state used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RestoreSaveState(const std::vector<MotionSaveState> &state) noexcept;

private:
    /**
     * @brief Lists the values used for surface.
     */
    enum class Surface : std::uint8_t { Ceiling, Floor };

    /**
     * @brief Stores the rule data used by this part of NeoBuild.
     */
    struct Rule
    {
        std::int16_t lotag = 0;
        std::int16_t hitag = 0;
        Surface surface = Surface::Ceiling;
        double openPosition = 0.0;
        double speed = 0.0;
    };

    /**
     * @brief Stores the motion data used by this part of NeoBuild.
     */
    struct Motion
    {
        std::int32_t sector = -1;
        Surface surface = Surface::Ceiling;
        double closedPosition = 0.0;
        double openPosition = 0.0;
        double targetPosition = 0.0;
        double speed = 0.0;
    };

    /**
     * @brief Finds rule using the supplied value.
     * @param lotag The lotag value used by this operation.
     * @param hitag The hitag value used by this operation.
     * @return Pointer to the requested object, or nullptr when unavailable.
     */
    const Rule *FindRule(std::int16_t lotag, std::int16_t hitag) const noexcept;
    /**
     * @brief Handles activate tag for this object.
     * @param tag The tag value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ActivateTag(const BuildNearTagResult &tag);
    /**
     * @brief Finds target sector using the supplied value.
     * @param tag The tag value used by this operation.
     * @return The find target sector value.
     */
    std::int32_t FindTargetSector(const BuildNearTagResult &tag) const noexcept;
    /**
     * @brief Returns the current surface position.
     * @param sector Index of the map sector for this position.
     * @param surface The surface value used by this operation.
     * @return The surface position value.
     */
    double GetSurfacePosition(std::int32_t sector, Surface surface) const noexcept;
    /**
     * @brief Sets the surface position to the value supplied by the caller.
     * @param sector Index of the map sector for this position.
     * @param surface The surface value used by this operation.
     * @param position Destination position in world coordinates.
     */
    void SetSurfacePosition(std::int32_t sector, Surface surface, double position) noexcept;

    const BuildGameImports *imports_ = nullptr;
    std::vector<Rule> rules_;
    std::vector<Motion> motions_;
};
