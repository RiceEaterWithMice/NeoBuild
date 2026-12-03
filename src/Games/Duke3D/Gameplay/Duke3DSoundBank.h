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
#include <utility>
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
        const bool hasSoundManifest = ReadAsset("DUKE3D.SOUNDS", data);
        if (hasSoundManifest)
        {
            if (!LoadSoundManifest(data, error))
            {
                Shutdown();
                return false;
            }
        } else if (!LoadLegacyUserSounds(error))
        {
            Shutdown();
            return false;
        }

        if (!LoadMusicManifest(error))
        {
            Shutdown();
            return false;
        }
        LoadLegacyMenuSounds();
        LoadLegacySoundNumbers();
        if (error) error->clear();
        return true;
    }

    // Sounds that map markers refer to by number, such as ambient loops. The
    // table comes from the legacy DEFS.CON and USER.CON data and is optional:
    // when either file is missing, numbered sounds are simply unavailable.
    struct NumberedSound
    {
        std::string path;
        std::int32_t priority = 0;
        std::int32_t flags = 0;
        std::int32_t volume = 0;
    };

    const NumberedSound *FindNumberedSound(std::int32_t number) const noexcept
    {
        const auto found = numbered_.find(number);
        return found == numbered_.end() ? nullptr : &found->second;
    }

    // Plays a numbered sound, loading its asset on first use. Returns 0 when the
    // sound is unknown, missing or no voice is free.
    BuildVoiceHandle PlayNumbered(std::int32_t number, BuildVoiceParams params = {},
                                   bool ambience = false)
    {
        if (!soundEnabled_ || (ambience && !ambienceEnabled_)) return 0;
        const NumberedSound *definition = FindNumberedSound(number);
        if (definition && (definition->flags & 4) != 0 && !voicesEnabled_) return 0;
        if (definition && (definition->flags & 8) != 0 && parentalLock_) return 0;

        const BuildSoundId sound = ResolveNumbered(number);
        if (!audio_ || sound < 0) return 0;
        const BuildVoiceHandle handle = audio_->Play(sound, params);
        if (handle > 0 && ambience)
        {
            ambienceVoices_.erase(std::remove_if(ambienceVoices_.begin(),
                ambienceVoices_.end(), [this](BuildVoiceHandle active)
                {
                    return !audio_->IsActive(active);
                }), ambienceVoices_.end());
            ambienceVoices_.push_back(handle);
        }
        return handle > 0 ? handle : 0;
    }

    void Shutdown() noexcept
    {
        StopMusic();
        if (audio_)
        {
            for (const auto &entry : sounds_)
                audio_->UnloadSound(entry.second);
            for (const auto &entry : numberedLoaded_)
                if (entry.second >= 0) audio_->UnloadSound(entry.second);
        }
        sounds_.clear();
        numbered_.clear();
        numberedLoaded_.clear();
        musicTracks_.clear();
        ambienceVoices_.clear();
        musicManifestRequired_ = false;
        soundEnabled_ = true;
        musicEnabled_ = true;
        voicesEnabled_ = true;
        ambienceEnabled_ = true;
        parentalLock_ = false;
        fileSystem_ = nullptr;
        audio_ = nullptr;
    }

    bool HasSound(const std::string &name) const noexcept
    {
        return sounds_.find(name) != sounds_.end();
    }

    bool Play(const std::string &name) const noexcept
    {
        if (!audio_ || !soundEnabled_) return false;
        if ((name == "skill_easy" || name == "skill_medium" ||
             name == "skill_hard" || name == "skill_impossible") && !voicesEnabled_)
            return false;
        const auto found = sounds_.find(name);
        return found != sounds_.end() && audio_->Play(found->second) > 0;
    }

    void SetSoundEnabled(bool enabled) noexcept
    {
        soundEnabled_ = enabled;
        if (!enabled) StopAllSounds();
    }

    void SetMusicEnabled(bool enabled) noexcept
    {
        const bool wasEnabled = musicEnabled_;
        musicEnabled_ = enabled;
        if (!audio_) return;
        if (!enabled) audio_->Music().Pause();
        else if (!wasEnabled) audio_->Music().Resume();
    }

    void SetVoicesEnabled(bool enabled) noexcept { voicesEnabled_ = enabled; }

    void SetAmbienceEnabled(bool enabled) noexcept
    {
        ambienceEnabled_ = enabled;
        if (!enabled && audio_)
        {
            for (const BuildVoiceHandle handle : ambienceVoices_)
                audio_->Stop(handle);
            ambienceVoices_.clear();
        }
    }

    void SetParentalLock(bool enabled) noexcept { parentalLock_ = enabled; }

    bool PlayMusic(const std::string &mapName, std::string *error = nullptr)
    {
        if (!audio_ || !fileSystem_)
        {
            if (error) *error = "audio and file-system services are not available";
            return false;
        }

        audio_->Music().Stop();
        if (!musicEnabled_)
        {
            if (error) error->clear();
            return true;
        }
        const auto found = musicTracks_.find(NormalizeMapName(mapName));
        if (found == musicTracks_.end())
        {
            if (musicManifestRequired_)
            {
                if (error) *error = "DUKE3D.MUSIC has no track for " + mapName;
                return false;
            }
            if (error) error->clear();
            return true;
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
        if (!musicEnabled_) audio_->Music().Pause();
        if (error) error->clear();
        return true;
    }

    bool PlayTitleMusic(std::string *error = nullptr)
    {
        if (!audio_ || !fileSystem_)
        {
            if (error) *error = "audio and file-system services are not available";
            return false;
        }

        audio_->Music().Stop();
        if (!musicEnabled_)
        {
            if (error) error->clear();
            return true;
        }
        const std::string path = FindTitleMusicTrack();
        std::vector<std::uint8_t> data;
        if (!ReadAsset(path, data))
        {
            if (path != "GRABBAG.MID" && ReadAsset("GRABBAG.MID", data))
            {
                // GRABBAG.MID is the first environment track in the original shareware data.
            } else
            {
                if (error) *error = "title music asset '" + path + "' is missing";
                return false;
            }
        }
        if (BuildMusic::MeasureMidi(data.data(), data.size()) == 0)
        {
            if (error) *error = "title music asset '" + path + "' is not a valid MIDI file";
            return false;
        }

        std::string musicError;
        if (!audio_->Music().Play(data.data(), data.size(), true, &musicError))
        {
            if (error) *error = "title music asset '" + path + "' could not be played: " + musicError;
            return false;
        }
        if (!musicEnabled_) audio_->Music().Pause();
        if (error) error->clear();
        return true;
    }

    void StopMusic() noexcept
    {
        if (audio_) audio_->Music().Stop();
    }

    void StopAllSounds() noexcept
    {
        if (audio_) audio_->StopAll();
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
    std::string FindTitleMusicTrack() const
    {
        std::vector<std::uint8_t> defs;
        if (ReadAsset("DEFS.CON", defs))
        {
            std::istringstream input(std::string(defs.begin(), defs.end()));
            std::string line;
            while (std::getline(input, line))
            {
                const std::size_t comment = line.find("//");
                if (comment != std::string::npos) line.erase(comment);
                std::istringstream row(line);
                std::string command;
                std::int32_t musicGroup = -1;
                if (!(row >> command >> musicGroup) ||
                    UpperCopy(command) != "MUSIC" || musicGroup != 0)
                    continue;

                std::string track;
                if (row >> track && IsSafeAssetPath(track)) return track;
            }
        }
        return "GRABBAG.MID";
    }

    void LoadLegacyMenuSounds()
    {
        if (!audio_) return;

        std::unordered_map<std::string, std::string> definitions;
        static constexpr const char *DefinitionFiles[] = { "DEFS.CON", "USER.CON" };
        for (const char *definitionFile : DefinitionFiles)
        {
            std::vector<std::uint8_t> data;
            if (!ReadAsset(definitionFile, data)) continue;

            std::istringstream input(std::string(data.begin(), data.end()));
            std::string line;
            while (std::getline(input, line))
            {
                const std::size_t comment = line.find("//");
                if (comment != std::string::npos) line.erase(comment);
                const std::size_t hash = line.find('#');
                if (hash != std::string::npos) line.erase(hash);

                std::istringstream row(line);
                std::string command;
                std::string name;
                std::string path;
                if (!(row >> command >> name >> path)) continue;
                if (UpperCopy(command) != "DEFINESOUND" || !IsSafeAssetPath(path)) continue;
                definitions[UpperCopy(name)] = path;
            }
        }

        struct MenuSoundAlias
        {
            const char *alias;
            const char *definition;
        };
        static constexpr MenuSoundAlias Aliases[] = {
            { "menu_move", "KICK_HIT" },
            { "menu_confirm", "PISTOL_BODYHIT" },
            { "menu_back", "EXITMENUSOUND" },
            { "intro_bomb", "PIPEBOMB_EXPLODE" },
            { "intro_flyby", "FLY_BY" },
            { "intro_finish", "NITEVISION_ONOFF" },
            { "skill_easy", "JIBBED_ACTOR6" },
            { "skill_medium", "BONUS_SPEECH1" },
            { "skill_hard", "DUKE_GETWEAPON2" },
            { "skill_impossible", "JIBBED_ACTOR5" }
        };

        for (const MenuSoundAlias &alias : Aliases)
        {
            if (sounds_.find(alias.alias) != sounds_.end()) continue;
            const auto found = definitions.find(alias.definition);
            if (found == definitions.end()) continue;
            std::string ignored;
            LoadSoundAsset(alias.alias, found->second, &ignored);
        }
    }

    bool ReadAsset(const std::string &path, std::vector<std::uint8_t> &data) const
    {
        return fileSystem_ &&
            (fileSystem_->ReadFile(path, data) || fileSystem_->ReadGroupEntry(path, data));
    }

    BuildSoundId ResolveNumbered(std::int32_t number)
    {
        const auto loaded = numberedLoaded_.find(number);
        if (loaded != numberedLoaded_.end()) return loaded->second;
        const NumberedSound *entry = FindNumberedSound(number);
        BuildSoundId sound = -1;
        std::vector<std::uint8_t> data;
        if (entry && audio_ && ReadAsset(entry->path, data))
            sound = audio_->LoadSound(data.data(), data.size());
        numberedLoaded_[number] = sound;
        return sound;
    }

    static std::string UpperCopy(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
        return text;
    }

    void LoadLegacySoundNumbers()
    {
        std::vector<std::uint8_t> defs;
        std::vector<std::uint8_t> user;
        if (!ReadAsset("DEFS.CON", defs) || !ReadAsset("USER.CON", user)) return;

        const auto forEachRow = [](const std::vector<std::uint8_t> &data, auto &&visit)
        {
            std::istringstream input(std::string(data.begin(), data.end()));
            std::string line;
            while (std::getline(input, line))
            {
                const std::size_t comment = line.find("//");
                if (comment != std::string::npos) line.erase(comment);
                std::istringstream row(line);
                visit(row);
            }
        };

        std::unordered_map<std::string, std::int32_t> numbers;
        forEachRow(defs, [&numbers](std::istringstream &row)
        {
            std::string command;
            std::string name;
            long value = 0;
            if (!(row >> command >> name >> value)) return;
            if (UpperCopy(command) != "DEFINE" || value < 0 || value > 4095) return;
            numbers.emplace(UpperCopy(name), static_cast<std::int32_t>(value));
        });

        forEachRow(user, [this, &numbers](std::istringstream &row)
        {
            std::string command;
            std::string name;
            NumberedSound sound;
            long pitchLow = 0;
            long pitchHigh = 0;
            if (!(row >> command >> name >> sound.path)) return;
            if (UpperCopy(command) != "DEFINESOUND" || !IsSafeAssetPath(sound.path)) return;
            row >> pitchLow >> pitchHigh >> sound.priority >> sound.flags >> sound.volume;
            const auto number = numbers.find(UpperCopy(name));
            if (number != numbers.end()) numbered_[number->second] = sound;
        });
    }

    bool LoadSoundAsset(const std::string &alias, const std::string &path,
                        std::string *error)
    {
        std::vector<std::uint8_t> data;
        if (!ReadAsset(path, data))
        {
            if (error) *error = "required sound asset '" + path +
                "' for alias '" + alias + "' is missing";
            return false;
        }

        std::string soundError;
        const BuildSoundId sound = audio_->LoadSound(data.data(), data.size(), &soundError);
        if (sound < 0)
        {
            if (error) *error = "required sound asset '" + path +
                "' for alias '" + alias + "' could not be loaded: " + soundError;
            return false;
        }

        const auto previous = sounds_.find(alias);
        if (previous != sounds_.end()) audio_->UnloadSound(previous->second);
        sounds_[alias] = sound;
        return true;
    }

    bool LoadSoundManifest(const std::vector<std::uint8_t> &data, std::string *error)
    {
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
            if (!(row >> name)) continue;
            if (!(row >> path) || !IsSafeAssetPath(path))
            {
                if (error) *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) +
                    " has an invalid alias or path";
                return false;
            }
            if (!LoadSoundAsset(name, path, error))
            {
                if (error && !error->empty())
                    *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) + ": " + *error;
                return false;
            }
        }

        static constexpr std::array<const char *, 11> RequiredSounds = {
            "enemy_death", "enemy_pain", "player_pain", "kick_fire", "pistol_fire",
            "shotgun_fire", "chaingun_fire", "rpg_fire", "pipebomb_throw",
            "bullet_impact", "explosion"
        };
        for (const char *name : RequiredSounds)
        {
            if (sounds_.find(name) == sounds_.end())
            {
                if (error) *error = "DUKE3D.SOUNDS is missing required sound alias '" +
                    std::string(name) + "'";
                return false;
            }
        }
        return true;
    }

    bool LoadLegacyUserSounds(std::string *error)
    {
        std::vector<std::uint8_t> data;
        if (!ReadAsset("USER.CON", data))
        {
            if (error) *error = "DUKE3D.SOUNDS is missing and USER.CON is unavailable for "
                "legacy sound discovery";
            return false;
        }

        std::unordered_map<std::string, std::string> definitions;
        const std::string text(data.begin(), data.end());
        std::istringstream input(text);
        std::string line;
        while (std::getline(input, line))
        {
            const std::size_t comment = line.find("//");
            if (comment != std::string::npos) line.erase(comment);
            const std::size_t hash = line.find('#');
            if (hash != std::string::npos) line.erase(hash);

            std::istringstream row(line);
            std::string command;
            std::string name;
            std::string path;
            if (!(row >> command >> name >> path)) continue;
            std::transform(command.begin(), command.end(), command.begin(),
                [](unsigned char character) { return static_cast<char>(std::tolower(character)); });
            if (command != "definesound" || !IsSafeAssetPath(path)) continue;
            std::transform(name.begin(), name.end(), name.begin(),
                [](unsigned char character) { return static_cast<char>(std::toupper(character)); });
            definitions[name] = path;
        }

        struct SoundAlias
        {
            const char *name;
            const char *definition;
            bool required;
        };
        static constexpr SoundAlias Aliases[] = {
            { "enemy_death", "PIG_DYING", true },
            { "enemy_pain", "PIG_PAIN", true },
            { "player_pain", "DUKE_LAND_HURT", true },
            { "kick_fire", "KICK_HIT", true },
            { "pistol_fire", "PISTOL_FIRE", true },
            { "shotgun_fire", "SHOTGUN_FIRE", true },
            { "chaingun_fire", "CHAINGUN_FIRE", true },
            { "rpg_fire", "RPG_SHOOT", true },
            { "pipebomb_throw", "PIPEBOMB_BOUNCE", true },
            { "shrinker_fire", "SHRINKER_FIRE", false },
            { "devastator_fire", "CAT_FIRE", false },
            { "tripmine_place", "LASERTRIP_ONWALL", false },
            { "freeze_fire", "CAT_FIRE", false },
            { "expander_fire", "EXPANDERSHOOT", false },
            { "bullet_impact", "PISTOL_BODYHIT", true },
            { "explosion", "RPG_EXPLODE", true }
        };

        for (const SoundAlias &alias : Aliases)
        {
            const auto found = definitions.find(alias.definition);
            if (found == definitions.end())
            {
                if (alias.required)
                {
                    if (error) *error = "USER.CON has no definesound entry for required alias '" +
                        std::string(alias.definition) + "'";
                    return false;
                }
                continue;
            }
            std::string soundError;
            if (!LoadSoundAsset(alias.name, found->second, &soundError))
            {
                if (alias.required)
                {
                    if (error) *error = "legacy sound " + std::string(alias.definition) +
                        ": " + soundError;
                    return false;
                }
            }
        }
        return true;
    }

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
        if (!ReadAsset("DUKE3D.MUSIC", data))
            return LoadSharewareMusic(error);

        musicManifestRequired_ = true;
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
            if (!ReadAsset(normalizedPath, midi))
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

    bool LoadSharewareMusic(std::string *error)
    {
        static constexpr std::pair<const char *, const char *> SharewareTracks[] = {
            { "E1L1", "STALKER.MID" },
            { "E1L2", "DETHTOLL.MID" },
            { "E1L3", "STREETS.MID" },
            { "E1L4", "WATRWLD1.MID" },
            { "E1L5", "SNAKE1.MID" },
            { "E1L6", "THECALL.MID" }
        };

        for (const auto &track : SharewareTracks)
        {
            std::vector<std::uint8_t> midi;
            if (!ReadAsset(track.second, midi)) continue;
            if (BuildMusic::MeasureMidi(midi.data(), midi.size()) == 0) continue;
            musicTracks_[track.first] = track.second;
        }

        // Music is optional when no manifest or known episode-one track set exists.
        if (error) error->clear();
        return true;
    }

    BuildAudio *audio_ = nullptr;
    BuildFileSystem *fileSystem_ = nullptr;
    std::unordered_map<std::string, BuildSoundId> sounds_;
    std::vector<BuildVoiceHandle> ambienceVoices_;
    bool soundEnabled_ = true;
    bool musicEnabled_ = true;
    bool voicesEnabled_ = true;
    bool ambienceEnabled_ = true;
    bool parentalLock_ = false;
    std::unordered_map<std::int32_t, NumberedSound> numbered_;
    std::unordered_map<std::int32_t, BuildSoundId> numberedLoaded_;
    std::unordered_map<std::string, std::string> musicTracks_;
    bool musicManifestRequired_ = false;
};
