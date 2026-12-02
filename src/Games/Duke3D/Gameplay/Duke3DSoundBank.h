#pragma once

#include <Audio/BuildAudio.h>
#include <SDK/BuildGame.h>
#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <filesystem>
#include <sstream>
#include <string>
#include <unordered_map>
#include <vector>

class Duke3DSoundBank final
{
public:
    bool Initialize(const BuildGameImports &imports, std::string *error = nullptr)
    {
        Shutdown();
        if (!imports.audio || !imports.fileSystem)
        {
            if (error) *error = "audio and file-system services are required";
            return false;
        }

        audio_ = imports.audio;
        fileSystem_ = imports.fileSystem;

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile("DUKE3D.SOUNDS", data) &&
            !fileSystem_->ReadGroupEntry("DUKE3D.SOUNDS", data))
        {
            if (error) *error = "required asset DUKE3D.SOUNDS is missing";
            Shutdown();
            return false;
        }

        const std::string text(data.begin(), data.end());
        std::istringstream input(text);
        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(input, line))
        {
            ++lineNumber;
            const std::size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);

            std::istringstream row(line);
            std::string name;
            std::string path;
            if (!(row >> name))
                continue;
            if (!(row >> path) || !IsSafeAssetPath(path))
            {
                if (error) *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) +
                    " has an invalid alias or path";
                Shutdown();
                return false;
            }

            const std::filesystem::path soundPath(path);
            std::string soundError;
            const BuildSoundId sound = audio_->LoadSoundFile(
                soundPath.lexically_normal().string(), &soundError);
            if (sound < 0)
            {
                if (error) *error = "required sound asset '" + path + "' for alias '" +
                    name + "' could not be loaded: " + soundError;
                Shutdown();
                return false;
            }

            const auto previous = sounds_.find(name);
            if (previous != sounds_.end())
                audio_->UnloadSound(previous->second);
            sounds_[name] = sound;
        }

        static constexpr std::array<const char *, 16> RequiredSounds = {
            "enemy_death", "enemy_pain", "player_pain",
            "kick_fire", "pistol_fire", "shotgun_fire", "chaingun_fire",
            "rpg_fire", "pipebomb_throw", "shrinker_fire", "devastator_fire",
            "tripmine_place", "freeze_fire", "expander_fire",
            "bullet_impact", "explosion"
        };
        for (const char *name : RequiredSounds)
        {
            if (sounds_.find(name) == sounds_.end())
            {
                if (error) *error = "DUKE3D.SOUNDS is missing required sound alias '" +
                    std::string(name) + "'";
                Shutdown();
                return false;
            }
        }

        if (!LoadMusicManifest(error))
        {
            Shutdown();
            return false;
        }
        if (error) error->clear();
        return true;
    }

    void Shutdown() noexcept
    {
        StopMusic();
        if (audio_)
            for (const auto &entry : sounds_)
                audio_->UnloadSound(entry.second);
        sounds_.clear();
        musicTracks_.clear();
        fileSystem_ = nullptr;
        audio_ = nullptr;
    }

    bool HasSound(const std::string &name) const noexcept
    {
        return sounds_.find(name) != sounds_.end();
    }

    bool Play(const std::string &name) const noexcept
    {
        if (!audio_) return false;
        const auto found = sounds_.find(name);
        return found != sounds_.end() && audio_->Play(found->second) > 0;
    }

    bool PlayMusic(const std::string &mapName, std::string *error = nullptr)
    {
        if (!audio_ || !fileSystem_)
        {
            if (error) *error = "audio and file-system services are not available";
            return false;
        }

        audio_->Music().Stop();
        const auto found = musicTracks_.find(NormalizeMapName(mapName));
        if (found == musicTracks_.end())
        {
            if (error) *error = "DUKE3D.MUSIC has no track for " + mapName;
            return false;
        }

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile(found->second, data) &&
            !fileSystem_->ReadGroupEntry(found->second, data))
        {
            if (error) *error = "required MIDI asset '" + found->second +
                "' for " + mapName + " is missing";
            return false;
        }

        std::string musicError;
        if (!audio_->Music().Play(data.data(), data.size(), true, &musicError))
        {
            if (error) *error = "required MIDI asset '" + found->second +
                "' for " + mapName + " is invalid: " + musicError;
            return false;
        }
        if (error) error->clear();
        return true;
    }

    void StopMusic() noexcept
    {
        if (audio_) audio_->Music().Stop();
    }

    void PauseMusic() noexcept
    {
        if (audio_) audio_->Music().Pause();
    }

    void ResumeMusic() noexcept
    {
        if (audio_) audio_->Music().Resume();
    }

private:
    static bool IsSafeAssetPath(const std::string &path)
    {
        const std::filesystem::path assetPath(path);
        if (path.empty() || path.find('\0') != std::string::npos ||
            assetPath.is_absolute() || assetPath.has_root_name() ||
            assetPath.has_root_directory())
            return false;

        for (const std::filesystem::path &component : assetPath)
            if (component == "..") return false;
        return true;
    }

    static std::string NormalizeMapName(const std::string &name)
    {
        std::string key = std::filesystem::path(name).stem().string();
        std::transform(key.begin(), key.end(), key.begin(),
            [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
        return key;
    }

    bool LoadMusicManifest(std::string *error)
    {
        if (!fileSystem_)
        {
            if (error) *error = "file-system service is not available";
            return false;
        }

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile("DUKE3D.MUSIC", data) &&
            !fileSystem_->ReadGroupEntry("DUKE3D.MUSIC", data))
        {
            if (error) *error = "required asset DUKE3D.MUSIC is missing";
            return false;
        }

        const std::string text(data.begin(), data.end());
        std::istringstream input(text);
        std::string line;
        std::size_t lineNumber = 0;
        while (std::getline(input, line))
        {
            ++lineNumber;
            const std::size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);

            std::istringstream row(line);
            std::string mapName;
            if (!(row >> mapName)) continue;

            std::string path;
            if (!(row >> path) || !IsSafeAssetPath(path))
            {
                if (error) *error = "DUKE3D.MUSIC line " + std::to_string(lineNumber) +
                    " has an invalid map name or path";
                return false;
            }

            const std::string key = NormalizeMapName(mapName);
            if (key.empty() || musicTracks_.find(key) != musicTracks_.end())
            {
                if (error) *error = "DUKE3D.MUSIC line " + std::to_string(lineNumber) +
                    " has an empty or duplicate map name";
                return false;
            }
            const std::string normalizedPath =
                std::filesystem::path(path).lexically_normal().string();
            std::vector<std::uint8_t> midi;
            if (!fileSystem_->ReadFile(normalizedPath, midi) &&
                !fileSystem_->ReadGroupEntry(normalizedPath, midi))
            {
                if (error) *error = "required MIDI asset '" + normalizedPath +
                    "' listed in DUKE3D.MUSIC is missing";
                return false;
            }
            if (BuildMusic::MeasureMidi(midi.data(), midi.size()) == 0)
            {
                if (error) *error = "required MIDI asset '" + normalizedPath +
                    "' listed in DUKE3D.MUSIC is invalid";
                return false;
            }
            musicTracks_[key] = normalizedPath;
        }

        if (musicTracks_.empty())
        {
            if (error) *error = "required asset DUKE3D.MUSIC contains no map tracks";
            return false;
        }
        return true;
    }

    BuildAudio *audio_ = nullptr;
    BuildFileSystem *fileSystem_ = nullptr;
    std::unordered_map<std::string, BuildSoundId> sounds_;
    std::unordered_map<std::string, std::string> musicTracks_;
};
