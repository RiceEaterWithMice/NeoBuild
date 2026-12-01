#pragma once

#include <Audio/BuildAudio.h>
#include <SDK/BuildGame.h>
#include <Resources/BuildFileSystem.h>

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
        std::vector<std::uint8_t> data;
        if (!imports.fileSystem->ReadFile("DUKE3D.SOUNDS", data) &&
            !imports.fileSystem->ReadGroupEntry("DUKE3D.SOUNDS", data))
            return true;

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
            if (!(row >> name >> path)) continue;

            const std::filesystem::path soundPath(path);
            if (path.find('\0') != std::string::npos ||
                soundPath.empty() || soundPath.is_absolute() ||
                soundPath.has_root_name() || soundPath.has_root_directory())
                continue;

            bool safePath = true;
            for (const std::filesystem::path &component : soundPath)
            {
                if (component == "..")
                {
                    safePath = false;
                    break;
                }
            }
            if (!safePath) continue;

            const BuildSoundId sound = audio_->LoadSoundFile(soundPath.lexically_normal().string());
            if (sound >= 0)
            {
                const auto previous = sounds_.find(name);
                if (previous != sounds_.end())
                    audio_->UnloadSound(previous->second);
                sounds_[name] = sound;
            }
        }
        return true;
    }

    void Shutdown() noexcept
    {
        if (audio_)
            for (const auto &entry : sounds_)
                audio_->UnloadSound(entry.second);
        sounds_.clear();
        audio_ = nullptr;
    }

    bool Play(const std::string &name) const noexcept
    {
        if (!audio_) return false;
        const auto found = sounds_.find(name);
        return found != sounds_.end() && audio_->Play(found->second) > 0;
    }

private:
    BuildAudio *audio_ = nullptr;
    std::unordered_map<std::string, BuildSoundId> sounds_;
};
