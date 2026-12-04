/**
 * @file Duke3DSettings.h
 * @brief Loads and saves the settings used by Duke3D.
 */
#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>

/**
 * @brief Loads and saves the settings used by Duke3D.
 */
struct Duke3DSettings
{
    /**
     * @brief Lists the values used for parental password result.
     */
    enum class ParentalPasswordResult : std::uint8_t
    {
        Empty,
        Invalid,
        Stored,
        Unlocked,
        Incorrect
    };
    double mouseSensitivity = 2.0;
    bool invertMouse = false;
    bool alwaysRun = false;

    bool detailHigh = true;
    bool shadowsEnabled = true;
    std::uint8_t screenTilting = 1;
    std::uint8_t screenSize = 64;
    std::uint8_t brightness = 63;

    bool soundEnabled = true;
    bool musicEnabled = true;
    std::uint8_t soundVolume = 255;
    std::uint8_t musicVolume = 255;
    bool dukeTalkEnabled = true;
    bool ambienceEnabled = true;
    bool reverseStereo = false;
    bool parentalLock = false;
    std::string parentalPassword;
    bool recordingDemo = false;

    /**
     * @brief Handles submit parental password for this object.
     * @param candidate The candidate value used by this operation.
     * @return The submit parental password value.
     */
    ParentalPasswordResult SubmitParentalPassword(const std::string &candidate);

    /**
     * @brief Loads the requested game data.
     * @param imports Engine services supplied when the game module starts.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Load(const BuildGameImports &imports, std::string *error = nullptr);
    /**
     * @brief Saves the current game data to the supplied destination.
     * @param imports Engine services supplied when the game module starts.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Save(const BuildGameImports &imports, std::string *error = nullptr) const;
    /**
     * @brief Loads from text from the configured game data.
     * @param source The source value used by this operation.
     * @param error Receives a readable explanation if the operation fails.
     * @return true when the operation succeeds; otherwise false.
     */
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    /**
     * @brief Handles to text for this object.
     * @return The to text value.
     */
    std::string ToText() const;
};
