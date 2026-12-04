/**
 * @file Duke3DPickupSystem.h
 * @brief Handles items that the player can collect from the world.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstddef>
#include <cstdint>
#include <unordered_map>

class Duke3DPlayerController;

/**
 * @brief Lists the values used for duke3 d pickup kind.
 */
enum class Duke3DPickupKind : std::uint8_t
{
    Health,
    Armor,
    Ammo,
    Weapon,
    Inventory,
    Keycard
};

/**
 * @brief Stores the duke3 d pickup definition data used by this part of NeoBuild.
 */
struct Duke3DPickupDefinition
{
    std::int32_t tile = -1;
    Duke3DPickupKind kind = Duke3DPickupKind::Health;
    std::int32_t amount = 0;
    std::int32_t item = 0;
    bool keycardFromSpritePalette = false;
};

/**
 * @brief Handles items that the player can collect from the world.
 */
class Duke3DPickupSystem final
{
public:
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
     * @brief Handles register definition for this object.
     * @param definition The definition value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool RegisterDefinition(const Duke3DPickupDefinition &definition);
    /**
     * @brief Advances game logic by one fixed simulation step.
     * @param player The player value used by this operation.
     * @return The fixed update value.
     */
    std::size_t FixedUpdate(Duke3DPlayerController &player);
    /**
     * @brief Returns the current collected count.
     * @return The collected count value.
     */
    std::size_t GetCollectedCount() const noexcept;
    /**
     * @brief Handles restore collected count for this object.
     * @param count The count value used by this operation.
     */
    void RestoreCollectedCount(std::size_t count) noexcept;

private:
    /**
     * @brief Applies pickup to the current object or world.
     * @param definition The definition value used by this operation.
     * @param spritePalette The sprite palette value used by this operation.
     * @param player The player value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ApplyPickup(const Duke3DPickupDefinition &definition,
                     std::uint8_t spritePalette,
                     Duke3DPlayerController &player) const;
    /**
     * @brief Handles hide sprite for this object.
     * @param index Index of the requested item.
     */
    void HideSprite(std::size_t index) noexcept;

    const BuildGameImports *imports_ = nullptr;
    std::unordered_map<std::int32_t, Duke3DPickupDefinition> definitions_;
    std::size_t collectedCount_ = 0;
};
