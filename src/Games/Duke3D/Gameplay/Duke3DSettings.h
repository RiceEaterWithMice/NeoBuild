#pragma once

#include <SDK/BuildGame.h>

#include <cstdint>
#include <string>

struct Duke3DSettings
{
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
    bool monstersOff = false;
    bool respawnMonsters = false;
    bool respawnItems = false;
    bool respawnInventory = false;
    bool messagesEnabled = true;
    std::string parentalPassword;
    bool recordingDemo = false;

    ParentalPasswordResult SubmitParentalPassword(const std::string &candidate);

    bool Load(const BuildGameImports &imports, std::string *error = nullptr);
    bool Save(const BuildGameImports &imports, std::string *error = nullptr) const;
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    std::string ToText() const;
};
