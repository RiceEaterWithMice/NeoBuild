#pragma once

#include <Audio/BuildAudio.h>
#include <SDK/BuildGame.h>
#include <Resources/BuildFileSystem.h>

#include <algorithm>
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
    bool Initialize(const BuildGameImports &imports)
    {
        Shutdown();
        if (!imports.audio || !imports.fileSystem) return false;

        audio_ = imports.audio;
        fileSystem_ = imports.fileSystem;

        std::vector<std::uint8_t> data;
        if (fileSystem_->ReadFile("DUKE3D.SOUNDS", data) ||
            fileSystem_->ReadGroupEntry("DUKE3D.SOUNDS", data))
        {
            const std::string text(data.begin(), data.end());
            std::istringstream input(text);
            std::string line;
            while (std::getline(input, line))
            {
                const std::size_t comment = line.find('#');
                if (comment != std::string::npos) line.erase(comment);

                std::istringstream row(line);
                std::string name;
                std::string path;
                if (!(row >> name >> path) || !IsSafeAssetPath(path)) continue;

                const std::filesystem::path soundPath(path);
                const BuildSoundId sound = audio_->LoadSoundFile(soundPath.lexically_normal().string());
                if (sound >= 0)
                {
                    const auto previous = sounds_.find(name);
                    if (previous != sounds_.end())
                        audio_->UnloadSound(previous->second);
                    sounds_[name] = sound;
                }
            }
        }

        LoadMusicManifest();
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

    bool Play(const std::string &name) const noexcept
    {
        if (!audio_) return false;
        const auto found = sounds_.find(name);
        return found != sounds_.end() && audio_->Play(found->second) > 0;
    }

    bool PlayMusic(const std::string &mapName)
    {
        if (!audio_ || !fileSystem_) return false;

        audio_->Music().Stop();
        const auto found = musicTracks_.find(NormalizeMapName(mapName));
        if (found == musicTracks_.end()) return false;

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile(found->second, data) &&
            !fileSystem_->ReadGroupEntry(found->second, data))
            return false;

        std::string error;
        return audio_->Music().Play(data.data(), data.size(), true, &error);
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

    void LoadMusicManifest()
    {
        if (!fileSystem_) return;

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile("DUKE3D.MUSIC", data) &&
            !fileSystem_->ReadGroupEntry("DUKE3D.MUSIC", data))
            return;

        const std::string text(data.begin(), data.end());
        std::istringstream input(text);
        std::string line;
        while (std::getline(input, line))
        {
            const std::size_t comment = line.find('#');
            if (comment != std::string::npos) line.erase(comment);

            std::istringstream row(line);
            std::string mapName;
            std::string path;
            if (!(row >> mapName >> path) || !IsSafeAssetPath(path)) continue;

            const std::string key = NormalizeMapName(mapName);
            if (!key.empty())
                musicTracks_[key] = std::filesystem::path(path).lexically_normal().string();
        }
    }

    BuildAudio *audio_ = nullptr;
    BuildFileSystem *fileSystem_ = nullptr;
    std::unordered_map<std::string, BuildSoundId> sounds_;
    std::unordered_map<std::string, std::string> musicTracks_;
};
