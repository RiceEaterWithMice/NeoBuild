#include "Duke3DSettings.h"

#include "Duke3DDataFile.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

namespace
{
bool ReadBoolean(std::istringstream &row, bool &value)
{
    int parsed = -1;
    if (!(row >> parsed) || (parsed != 0 && parsed != 1)) return false;
    value = parsed != 0;
    return true;
}

bool ReadInteger(std::istringstream &row, int minimum, int maximum, int &value)
{
    int parsed = 0;
    if (!(row >> parsed) || parsed < minimum || parsed > maximum) return false;
    value = parsed;
    return true;
}
}

bool Duke3DSettings::Load(const BuildGameImports &imports, std::string *error)
{
    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.CFG", source)) return true;
    return LoadFromText(source, error);
}

bool Duke3DSettings::Save(const BuildGameImports &imports, std::string *error) const
{
    if (!imports.fileSystem)
    {
        if (error) *error = "engine file service is not available";
        return false;
    }

    const std::string text = ToText();
    const std::vector<std::uint8_t> bytes(text.begin(), text.end());
    if (!imports.fileSystem->WriteFile("DUKE3D.CFG", bytes))
    {
        if (error) *error = "could not write DUKE3D.CFG";
        return false;
    }
    return true;
}

Duke3DSettings::ParentalPasswordResult Duke3DSettings::SubmitParentalPassword(
    const std::string &candidate)
{
    if (candidate.empty()) return ParentalPasswordResult::Empty;
    if (candidate.size() > 19 ||
        std::any_of(candidate.begin(), candidate.end(), [](unsigned char value)
        {
            return value < 33u || value > 126u || value == '#';
        }))
        return ParentalPasswordResult::Invalid;

    if (parentalPassword.empty() || !parentalLock)
    {
        parentalPassword = candidate;
        return ParentalPasswordResult::Stored;
    }
    if (candidate == parentalPassword)
    {
        parentalLock = false;
        return ParentalPasswordResult::Unlocked;
    }
    return ParentalPasswordResult::Incorrect;
}

bool Duke3DSettings::LoadFromText(const std::string &source, std::string *error)
{
    if (source.size() > 16u * 1024u)
    {
        if (error) *error = "settings file is larger than 16 KiB";
        return false;
    }

    Duke3DSettings parsed;
    std::istringstream input(source);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream row(line);
        std::string key;
        if (!(row >> key)) continue;

        int integer = 0;
        bool boolean = false;
        if (key == "mouse_sensitivity")
        {
            double value = 0.0;
            if (!(row >> value) || !std::isfinite(value) || value < 0.1 || value > 10.0)
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": sensitivity must be 0.1 through 10";
                return false;
            }
            parsed.mouseSensitivity = value;
        } else if (key == "parental_password")
        {
            std::string password;
            if (!(row >> password) || password.size() > 19 ||
                std::any_of(password.begin(), password.end(), [](unsigned char value)
                {
                    return value < 33u || value > 126u || value == '#';
                }))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": parental password must contain 1 through 19 printable non-space ASCII characters";
                return false;
            }
            parsed.parentalPassword = std::move(password);
        } else if (key == "invert_mouse" || key == "always_run" ||
                   key == "detail_high" || key == "shadows_enabled" ||
                   key == "sound_enabled" || key == "music_enabled" ||
                   key == "duke_talk_enabled" || key == "ambience_enabled" ||
                   key == "reverse_stereo" || key == "parental_lock" ||
                   key == "monsters_off" || key == "respawn_monsters" ||
                   key == "respawn_items" || key == "respawn_inventory" ||
                   key == "messages_enabled")
        {
            if (!ReadBoolean(row, boolean))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": expected 0 or 1";
                return false;
            }
            if (key == "invert_mouse") parsed.invertMouse = boolean;
            else if (key == "always_run") parsed.alwaysRun = boolean;
            else if (key == "detail_high") parsed.detailHigh = boolean;
            else if (key == "shadows_enabled") parsed.shadowsEnabled = boolean;
            else if (key == "sound_enabled") parsed.soundEnabled = boolean;
            else if (key == "music_enabled") parsed.musicEnabled = boolean;
            else if (key == "duke_talk_enabled") parsed.dukeTalkEnabled = boolean;
            else if (key == "ambience_enabled") parsed.ambienceEnabled = boolean;
            else if (key == "reverse_stereo") parsed.reverseStereo = boolean;
            else if (key == "monsters_off") parsed.monstersOff = boolean;
            else if (key == "respawn_monsters") parsed.respawnMonsters = boolean;
            else if (key == "respawn_items") parsed.respawnItems = boolean;
            else if (key == "respawn_inventory") parsed.respawnInventory = boolean;
            else if (key == "messages_enabled") parsed.messagesEnabled = boolean;
            else parsed.parentalLock = boolean;
        } else if (key == "screen_tilting")
        {
            if (!ReadInteger(row, 0, 2, integer))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": screen tilting must be 0, 1 or 2";
                return false;
            }
            parsed.screenTilting = static_cast<std::uint8_t>(integer);
        } else if (key == "screen_size")
        {
            if (!ReadInteger(row, 0, 64, integer))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": screen size must be 0 through 64";
                return false;
            }
            parsed.screenSize = static_cast<std::uint8_t>(integer);
        } else if (key == "brightness")
        {
            if (!ReadInteger(row, 0, 63, integer))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": brightness must be 0 through 56";
                return false;
            }
            parsed.brightness = static_cast<std::uint8_t>(integer);
        } else if (key == "sound_volume" || key == "music_volume")
        {
            if (!ReadInteger(row, 0, 255, integer))
            {
                if (error) *error = "line " + std::to_string(lineNumber) +
                    ": volume must be 0 through 255";
                return false;
            }
            if (key == "sound_volume") parsed.soundVolume = static_cast<std::uint8_t>(integer);
            else parsed.musicVolume = static_cast<std::uint8_t>(integer);
        } else
        {
            if (error) *error = "line " + std::to_string(lineNumber) +
                ": unknown setting '" + key + "'";
            return false;
        }

        std::string extra;
        if (row >> extra)
        {
            if (error) *error = "line " + std::to_string(lineNumber) +
                ": unexpected extra value";
            return false;
        }
    }

    mouseSensitivity = parsed.mouseSensitivity;
    invertMouse = parsed.invertMouse;
    alwaysRun = parsed.alwaysRun;
    detailHigh = parsed.detailHigh;
    shadowsEnabled = parsed.shadowsEnabled;
    screenTilting = parsed.screenTilting;
    screenSize = parsed.screenSize;
    brightness = parsed.brightness;
    soundEnabled = parsed.soundEnabled;
    musicEnabled = parsed.musicEnabled;
    soundVolume = parsed.soundVolume;
    musicVolume = parsed.musicVolume;
    dukeTalkEnabled = parsed.dukeTalkEnabled;
    ambienceEnabled = parsed.ambienceEnabled;
    reverseStereo = parsed.reverseStereo;
    parentalLock = parsed.parentalLock;
    monstersOff = parsed.monstersOff;
    respawnMonsters = parsed.respawnMonsters;
    respawnItems = parsed.respawnItems;
    respawnInventory = parsed.respawnInventory;
    messagesEnabled = parsed.messagesEnabled;
    parentalPassword = parsed.parentalPassword;
    recordingDemo = false;
    if (error) error->clear();
    return true;
}

std::string Duke3DSettings::ToText() const
{
    std::ostringstream output;
    output << "# Duke3D player and audio/video settings\n"
           << std::fixed << std::setprecision(2)
           << "mouse_sensitivity " << std::clamp(mouseSensitivity, 0.1, 10.0) << '\n'
           << "invert_mouse " << (invertMouse ? 1 : 0) << '\n'
           << "always_run " << (alwaysRun ? 1 : 0) << '\n'
           << "detail_high " << (detailHigh ? 1 : 0) << '\n'
           << "shadows_enabled " << (shadowsEnabled ? 1 : 0) << '\n'
           << "screen_tilting " << static_cast<unsigned int>(std::min<std::uint8_t>(screenTilting, 2)) << '\n'
           << "screen_size " << static_cast<unsigned int>(std::min<std::uint8_t>(screenSize, 64)) << '\n'
           << "brightness " << static_cast<unsigned int>(std::min<std::uint8_t>(brightness, 63)) << '\n'
           << "sound_enabled " << (soundEnabled ? 1 : 0) << '\n'
           << "music_enabled " << (musicEnabled ? 1 : 0) << '\n'
           << "sound_volume " << static_cast<unsigned int>(soundVolume) << '\n'
           << "music_volume " << static_cast<unsigned int>(musicVolume) << '\n'
           << "duke_talk_enabled " << (dukeTalkEnabled ? 1 : 0) << '\n'
           << "ambience_enabled " << (ambienceEnabled ? 1 : 0) << '\n'
           << "reverse_stereo " << (reverseStereo ? 1 : 0) << '\n'
           << "parental_lock " << (parentalLock ? 1 : 0) << '\n'
           << "monsters_off " << (monstersOff ? 1 : 0) << '\n'
           << "respawn_monsters " << (respawnMonsters ? 1 : 0) << '\n'
           << "respawn_items " << (respawnItems ? 1 : 0) << '\n'
           << "respawn_inventory " << (respawnInventory ? 1 : 0) << '\n'
           << "messages_enabled " << (messagesEnabled ? 1 : 0) << '\n';
    if (!parentalPassword.empty())
        output << "parental_password " << parentalPassword << '\n';
    return output.str();
}
