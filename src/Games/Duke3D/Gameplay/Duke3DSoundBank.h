#pragma once

#include <Audio/BuildAudio.h>
#include <SDK/BuildGame.h>
#include <Resources/BuildFileSystem.h>
#include "Duke3DPlutoRuntime.h"
#include <Core/BuildWorld.h>
#include <Geometry/BuildGeometry.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cmath>
#include <random>
#include <unordered_set>
#include <filesystem>
#include <iterator>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

class Duke3DSoundBank final
{
public:
    static constexpr std::uint32_t DefaultMaximumVoices = 8;

    bool Initialize(const BuildGameImports &imports, std::string *error = nullptr,
                    const Duke3DPlutoRuntime *conRuntime = nullptr)
    {
        Shutdown();
        if (!imports.audio || !imports.fileSystem)
        {
            if (error) *error = "audio and file-system services are required";
            return false;
        }

        imports_ = &imports;
        audio_ = imports.audio;
        originalMaximumVoices_ = audio_->GetMaximumVoices();
        hasOriginalMaximumVoices_ = true;
        audio_->SetMaximumVoices(DefaultMaximumVoices);
        fileSystem_ = imports.fileSystem;
        conRuntime_ = conRuntime;
        conMusicDefinitionsAvailable_ =
            conRuntime_ && conRuntime_->HasMusicDefinitions();
        LoadLegacySoundDefinitions();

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
        ApplyLegacyAliasMetadata();
        voiceFinishedListenerId_ = audio_->AddVoiceFinishedListener(
            [this](BuildVoiceHandle handle, std::uint64_t)
            {
                HandleVoiceFinished(handle);
            });
        if (voiceFinishedListenerId_ == 0)
        {
            if (error) *error = "could not register the Duke3D sound completion listener";
            Shutdown();
            return false;
        }
        if (error) error->clear();
        return true;
    }

    // Sounds that map markers refer to by number, such as ambient loops. The
    // table comes from the legacy DEFS.CON and USER.CON data and is optional:
    // when either file is missing, numbered sounds are simply unavailable.
    struct NumberedSound
    {
        std::string path;
        std::int32_t pitchMin = 0;
        std::int32_t pitchMax = 0;
        std::int32_t priority = 0;
        std::int32_t flags = 0;
        std::int32_t volumeAdjustment = 0;
        std::int32_t number = -1;
    };

    // These values are shared by USER.CON, DEFS.CON and MUSICANDSFX markers.
    static constexpr std::int32_t LoopFlag = 1;
    static constexpr std::int32_t ReservedFlag = 2;
    static constexpr std::int32_t PlayerVoiceFlag = 4;
    static constexpr std::int32_t ParentalLockFlag = 8;
    static constexpr std::int32_t GlobalFlag = 16;
    static constexpr std::int32_t DukeTagFlag = 128;

    static bool ParseMetadataFields(std::istringstream &row, NumberedSound &definition,
                                    bool &hasMetadata, std::string *error = nullptr)
    {
        row >> std::ws;
        if (row.eof())
        {
            hasMetadata = false;
            return true;
        }

        long pitchLow = 0;
        long pitchHigh = 0;
        long priority = 0;
        long flags = 0;
        long volumeAdjustment = 0;
        std::string extra;
        if (!(row >> pitchLow >> pitchHigh >> priority >> flags >> volumeAdjustment) ||
            (row >> extra) ||
            pitchLow < -12000 || pitchLow > 12000 ||
            pitchHigh < -12000 || pitchHigh > 12000 ||
            priority < 0 || priority > 255 ||
            flags < 0 || flags > 255 ||
            volumeAdjustment < -32768 || volumeAdjustment > 32767)
        {
            if (error) *error = "expected pitch minimum, pitch maximum, priority, flags and volume adjustment";
            return false;
        }

        definition.pitchMin = static_cast<std::int32_t>(pitchLow);
        definition.pitchMax = static_cast<std::int32_t>(pitchHigh);
        definition.priority = static_cast<std::int32_t>(priority);
        definition.flags = static_cast<std::int32_t>(flags);
        definition.volumeAdjustment = static_cast<std::int32_t>(volumeAdjustment);
        hasMetadata = true;
        return true;
    }

    void StopVoice(BuildVoiceHandle handle) noexcept
    {
        if (!audio_ || handle <= 0) return;
        const auto active = std::find_if(activeVoices_.begin(), activeVoices_.end(),
            [handle](const ActiveVoice &voice) { return voice.handle == handle; });
        const bool releasesSpriteSlot = active != activeVoices_.end() &&
            active->spriteOwned && active->number >= 0;
        const std::int32_t number = active == activeVoices_.end()
            ? -1 : active->number;

        audio_->Stop(handle);
        activeVoices_.erase(std::remove_if(activeVoices_.begin(), activeVoices_.end(),
            [handle](const ActiveVoice &voice) { return voice.handle == handle; }),
            activeVoices_.end());
        ambienceVoices_.erase(std::remove(ambienceVoices_.begin(),
            ambienceVoices_.end(), handle), ambienceVoices_.end());
        if (releasesSpriteSlot) CompleteSpriteSound(number);
    }

    bool StopNumbered(std::int32_t number) noexcept
    {
        if (!audio_ || number < 0) return false;
        const auto latest = std::find_if(activeVoices_.rbegin(), activeVoices_.rend(),
            [number](const ActiveVoice &voice) { return voice.number == number; });
        if (latest == activeVoices_.rend()) return false;

        const BuildVoiceHandle handle = latest->handle;
        StopVoice(handle);
        return true;
    }

    // CON stops the voice stored in the final SoundOwner slot.
    bool StopLatestSpriteNumbered(std::int32_t number) noexcept
    {
        if (!audio_ || number < 0) return false;
        const auto found = spriteSoundOwners_.find(number);
        if (found == spriteSoundOwners_.end() || found->second.count == 0)
            return false;

        const BuildVoiceHandle handle =
            found->second.slots[found->second.count - 1].handle;
        const auto active = std::find_if(activeVoices_.begin(), activeVoices_.end(),
            [handle, number](const ActiveVoice &voice)
            {
                return voice.handle == handle && voice.number == number &&
                    voice.spriteOwned;
            });
        if (active != activeVoices_.end())
            StopVoice(handle);
        else
        {
            if (handle > 0) audio_->Stop(handle);
            CompleteSpriteSound(number);
        }
        return true;
    }

    bool StopNumberedFromOwner(std::int32_t number, std::int32_t owner) noexcept
    {
        if (!audio_ || number < 0 || owner < 0) return false;
        const auto found = spriteSoundOwners_.find(number);
        if (found == spriteSoundOwners_.end() || found->second.count == 0)
            return false;

        const auto slotEnd = found->second.slots.begin() + found->second.count;
        const auto slot = std::find_if(found->second.slots.begin(), slotEnd,
            [owner](const SpriteSoundOwnerSlot &entry)
            {
                return entry.owner == owner;
            });
        if (slot == slotEnd) return false;

        const BuildVoiceHandle handle = slot->handle;
        const auto active = std::find_if(activeVoices_.begin(), activeVoices_.end(),
            [handle, number](const ActiveVoice &voice)
            {
                return voice.handle == handle && voice.number == number &&
                    voice.spriteOwned;
            });
        if (active != activeVoices_.end())
            StopVoice(handle);
        else if (handle > 0)
            audio_->Stop(handle);
        return true;
    }

    // Reapply pan and distance for every sprite-owned xyzsound voice.
    std::uint32_t UpdateOwnedVoices()
    {
        if (!imports_ || !imports_->world || !audio_) return 0;
        struct SourceVoice
        {
            BuildVoiceHandle handle = 0;
            std::int32_t owner = -1;
            double attenuationRadius = 0.0;
        };

        std::vector<SourceVoice> sources;
        for (const auto &entry : spriteSoundOwners_)
        {
            const SpriteSoundOwnerList &ownerList = entry.second;
            for (std::size_t slotIndex = 0; slotIndex < ownerList.count; ++slotIndex)
            {
                const SpriteSoundOwnerSlot &slot = ownerList.slots[slotIndex];
                if (slot.owner < 0 || slot.handle <= 0) continue;

                const auto active = std::find_if(activeVoices_.begin(), activeVoices_.end(),
                    [&slot](const ActiveVoice &voice)
                    {
                        return voice.handle == slot.handle && voice.positional;
                    });
                const double attenuationRadius = active == activeVoices_.end()
                    ? 0.0 : active->attenuationRadius;
                sources.push_back({ slot.handle, slot.owner, attenuationRadius });
            }
        }

        std::uint32_t updated = 0;
        for (const SourceVoice &source : sources)
        {
            if (source.owner >= static_cast<std::int32_t>(imports_->world->sprites.size()))
            {
                StopVoice(source.handle);
                continue;
            }

            const BuildSprite &sprite =
                imports_->world->sprites[static_cast<std::size_t>(source.owner)];
            if (sprite.sector < 0 ||
                static_cast<std::size_t>(sprite.sector) >= imports_->world->sectors.size())
            {
                StopVoice(source.handle);
                continue;
            }

            if (UpdateVoicePosition(source.handle, sprite.position, sprite.sector,
                                    source.attenuationRadius))
                ++updated;
        }
        return updated;
    }

    const NumberedSound *FindNumberedSound(std::int32_t number) const noexcept
    {
        const auto found = numbered_.find(number);
        return found == numbered_.end() ? nullptr : &found->second;
    }

    // Returns the sound metadata joined from DEFS.CON and USER.CON.
    const NumberedSound *FindAliasDefinition(const std::string &name) const noexcept
    {
        const auto found = aliasDefinitions_.find(name);
        return found == aliasDefinitions_.end() ? nullptr : &found->second;
    }

    // Plays a sound number after applying its original definesound settings.
    BuildVoiceHandle PlayNumbered(std::int32_t number, BuildVoiceParams params = {},
                                  bool ambience = false)
    {
        if (!audio_) return 0;
        const NumberedSound *definition = FindNumberedSound(number);
        if (!definition) return 0;
        const BuildSoundId sound = ResolveNumbered(number);
        if (sound < 0) return 0;
        return PlayDefinition(sound, number, {}, *definition, params,
            nullptr, -1, 0.0, ambience, -1);
    }

    // Plays a numbered effect from a map object, using its position and marker radius.
    BuildVoiceHandle PlayNumberedAt(std::int32_t number, const BuildVector3 &position,
                                    std::int32_t sector, BuildVoiceParams params = {},
                                    bool ambience = false, std::int32_t owner = -1,
                                    double attenuationRadius = 0.0)
    {
        if (!audio_) return 0;
        const NumberedSound *definition = FindNumberedSound(number);
        if (!definition) return 0;
        const BuildSoundId sound = ResolveNumbered(number);
        if (sound < 0) return 0;
        return PlayDefinition(sound, number, {}, *definition, params,
            &position, sector, attenuationRadius, ambience, owner);
    }

    // Plays an alias at a world position. The source sector is used for sound occlusion.
    BuildVoiceHandle PlayAt(const std::string &name, const BuildVector3 &position,
                            std::int32_t sector, BuildVoiceParams params = {},
                            std::int32_t owner = -1)
    {
        if (!audio_ || !soundEnabled_) return 0;
        const auto found = sounds_.find(name);
        if (found == sounds_.end()) return 0;
        const auto metadata = aliasDefinitions_.find(name);
        const NumberedSound definition = metadata == aliasDefinitions_.end()
            ? NumberedSound{} : metadata->second;
        return PlayDefinition(found->second, definition.number, name, definition,
            params, &position, sector, 0.0, false, owner);
    }

    // Updates the panning of an active positional sound as the listener moves.
    bool UpdateVoicePosition(BuildVoiceHandle handle, const BuildVector3 &position,
                             std::int32_t sector, double attenuationRadius = 0.0)
    {
        if (!audio_) return false;
        bool beyondAudibleRange = false;
        for (ActiveVoice &voice : activeVoices_)
        {
            if (voice.handle != handle) continue;
            if (!voice.positional) return false;
            BuildVoiceParams spatial;
            spatial.volume = voice.baseVolume;
            if (!PrepareSpatialParams(voice.definition, voice.number, voice.alias,
                    position, sector, attenuationRadius, voice.ambience, spatial))
            {
                beyondAudibleRange = true;
                break;
            }
            voice.position = position;
            voice.sector = sector;
            voice.attenuationRadius = attenuationRadius;
            return audio_->SetPan(handle, spatial.volume, spatial.left, spatial.right);
        }

        if (beyondAudibleRange) StopVoice(handle);
        return false;
    }

    void Shutdown() noexcept
    {
        if (audio_ && voiceFinishedListenerId_ != 0)
            audio_->RemoveVoiceFinishedListener(voiceFinishedListenerId_);
        voiceFinishedListenerId_ = 0;
        StopMusic();
        StopAllSounds();
        if (audio_)
        {
            for (const auto &entry : sounds_)
                audio_->UnloadSound(entry.second);
            for (const auto &entry : numberedLoaded_)
                if (entry.second >= 0) audio_->UnloadSound(entry.second);
        }
        sounds_.clear();
        aliasDefinitions_.clear();
        explicitAliasMetadata_.clear();
        legacyDefinitions_.clear();
        activeVoices_.clear();
        numbered_.clear();
        numberedLoaded_.clear();
        musicTracks_.clear();
        ambienceVoices_.clear();
        musicManifestRequired_ = false;
        conMusicDefinitionsAvailable_ = false;
        soundEnabled_ = true;
        musicEnabled_ = true;
        voicesEnabled_ = true;
        ambienceEnabled_ = true;
        parentalLock_ = false;
        if (audio_ && hasOriginalMaximumVoices_)
            audio_->SetMaximumVoices(originalMaximumVoices_);
        originalMaximumVoices_ = 0;
        hasOriginalMaximumVoices_ = false;
        imports_ = nullptr;
        fileSystem_ = nullptr;
        conRuntime_ = nullptr;
        audio_ = nullptr;
    }

    bool HasSound(const std::string &name) const noexcept
    {
        return sounds_.find(name) != sounds_.end();
    }

    bool HasActiveVoiceForOwner(std::int32_t owner) const noexcept
    {
        if (!audio_ || owner < 0) return false;
        return std::any_of(activeVoices_.begin(), activeVoices_.end(),
            [this, owner](const ActiveVoice &voice)
            {
                return voice.owner == owner && audio_->IsActive(voice.handle);
            });
    }

    // Atomic ifnosounds checks slot zero for each numbered sound.
    bool HasFirstSpriteOwnerForActor(std::int32_t owner)
    {
        if (!audio_ || owner < 0) return false;
        for (const auto &entry : spriteSoundOwners_)
        {
            const SpriteSoundOwnerList &ownerList = entry.second;
            if (entry.first > 0 && ownerList.count > 0 &&
                ownerList.slots[0].owner == owner)
                return true;
        }
        return false;
    }

    bool HasActiveNumberedSound(std::int32_t number)
    {
        if (!audio_ || number < 0) return false;
        return std::any_of(activeVoices_.begin(), activeVoices_.end(),
            [number](const ActiveVoice &voice)
            {
                return voice.number == number;
            });
    }

    // Sound[num].num in Atomic is the number of occupied owner slots.
    bool HasActiveSpriteNumberedSound(std::int32_t number)
    {
        if (!audio_ || number < 0) return false;
        return GetSpriteSoundCount(number) > 0;
    }

    BuildVoiceHandle Play(const std::string &name, BuildVoiceParams params = {})
    {
        if (!audio_ || !soundEnabled_) return 0;
        const auto found = sounds_.find(name);
        if (found == sounds_.end()) return 0;
        const auto metadata = aliasDefinitions_.find(name);
        const NumberedSound definition = metadata == aliasDefinitions_.end()
            ? NumberedSound{} : metadata->second;
        return PlayDefinition(found->second, definition.number, name, definition,
            params, nullptr, -1, 0.0, false, -1);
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
        if (enabled || !audio_) return;
        for (std::size_t index = activeVoices_.size(); index > 0; --index)
            if (activeVoices_[index - 1].ambience)
                StopVoice(activeVoices_[index - 1].handle);
    }

    bool IsAmbienceEnabled() const noexcept { return ambienceEnabled_; }
    bool IsSoundEnabled() const noexcept { return soundEnabled_; }

    void SetParentalLock(bool enabled) noexcept { parentalLock_ = enabled; }

    bool GetMusicTrackForMap(const std::string &mapName, std::string &track) const
    {
        track.clear();
        const auto found = musicTracks_.find(NormalizeMapName(mapName));
        if (found != musicTracks_.end())
        {
            track = found->second;
            return true;
        }
        if (musicManifestRequired_ || !conMusicDefinitionsAvailable_ || !conRuntime_)
            return false;
        return conRuntime_->GetMusicTrackForMap(mapName, track);
    }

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
        std::string track;
        if (!GetMusicTrackForMap(mapName, track))
        {
            if (musicManifestRequired_)
            {
                if (error) *error = "DUKE3D.MUSIC has no track for " + mapName;
                return false;
            }
            if (error) error->clear();
            return true;
        }
        if (!IsSafeAssetPath(track))
        {
            if (error) *error = "CON music definition for " + mapName +
                " contains an unsafe MIDI path";
            return false;
        }

        std::vector<std::uint8_t> data;
        if (!fileSystem_->ReadFile(track, data) &&
            !fileSystem_->ReadGroupEntry(track, data))
        {
            if (error) *error = "required MIDI asset '" + track +
                "' for " + mapName + " is missing";
            return false;
        }
        if (BuildMusic::MeasureMidi(data.data(), data.size()) == 0)
        {
            if (error) *error = "required MIDI asset '" + track +
                "' for " + mapName + " is invalid";
            return false;
        }

        std::string musicError;
        if (!audio_->Music().Play(data.data(), data.size(), true, &musicError))
        {
            if (error) *error = "required MIDI asset '" + track +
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
            if (!conMusicDefinitionsAvailable_ &&
                path != "GRABBAG.MID" && ReadAsset("GRABBAG.MID", data))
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
        if (audio_)
        {
            for (const ActiveVoice &voice : activeVoices_)
                audio_->Stop(voice.handle);
        }
        activeVoices_.clear();
        ambienceVoices_.clear();
        spriteSoundOwners_.clear();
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
    void HandleVoiceFinished(BuildVoiceHandle handle) noexcept
    {
        const auto active = std::find_if(activeVoices_.begin(), activeVoices_.end(),
            [handle](const ActiveVoice &voice)
            {
                return voice.handle == handle;
            });
        if (active == activeVoices_.end()) return;

        const bool releasesSpriteSlot = active->spriteOwned && active->number >= 0;
        const std::int32_t number = active->number;
        activeVoices_.erase(active);
        ambienceVoices_.erase(std::remove(ambienceVoices_.begin(),
            ambienceVoices_.end(), handle), ambienceVoices_.end());
        if (releasesSpriteSlot) CompleteSpriteSound(number);
    }

    std::string FindTitleMusicTrack() const
    {
        if (conMusicDefinitionsAvailable_ && conRuntime_)
        {
            std::string track;
            if (conRuntime_->GetMusicTrack(0, 0, track) && IsSafeAssetPath(track))
                return track;
        }

        std::vector<std::uint8_t> defs;
        if (ReadLegacyConAsset("DEFS.CON", defs))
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
            const auto found = legacyDefinitions_.find(UpperCopy(alias.definition));
            if (found == legacyDefinitions_.end()) continue;
            if (sounds_.find(alias.alias) == sounds_.end())
            {
                std::string ignored;
                if (!LoadSoundAsset(alias.alias, found->second.path, &ignored)) continue;
            }
            ApplyLegacyAlias(alias.alias, alias.definition);
        }
    }

    bool ReadAsset(const std::string &path, std::vector<std::uint8_t> &data) const
    {
        return fileSystem_ &&
            (fileSystem_->ReadFile(path, data) || fileSystem_->ReadGroupEntry(path, data));
    }

    bool ReadLegacyConAsset(const std::string &path, std::vector<std::uint8_t> &data) const
    {
        if (ReadAsset(path, data)) return true;
        if (!conRuntime_) return false;

        std::string source;
        if (!conRuntime_->GetConFileText(path, source)) return false;
        data.assign(source.begin(), source.end());
        return true;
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

    void LoadLegacySoundDefinitions()
    {
        std::vector<std::uint8_t> defs;
        std::vector<std::uint8_t> user;
        if (!ReadLegacyConAsset("USER.CON", user)) return;

        std::unordered_map<std::string, std::int32_t> numbers;
        if (ReadLegacyConAsset("DEFS.CON", defs))
        {
            std::istringstream input(std::string(defs.begin(), defs.end()));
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
                long number = -1;
                if (!(row >> command >> name >> number) ||
                    UpperCopy(command) != "DEFINE" || number < 0 || number > 449)
                    continue;
                numbers.emplace(UpperCopy(name), static_cast<std::int32_t>(number));
            }
        }

        std::istringstream input(std::string(user.begin(), user.end()));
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
            NumberedSound definition;
            if (!(row >> command >> name >> definition.path) ||
                UpperCopy(command) != "DEFINESOUND" ||
                !IsSafeAssetPath(definition.path))
                continue;

            bool hasMetadata = false;
            if (!ParseMetadataFields(row, definition, hasMetadata)) continue;

            const std::string key = UpperCopy(name);
            const auto number = numbers.find(key);
            if (number != numbers.end())
            {
                definition.number = number->second;
                numbered_[number->second] = definition;
            }
            legacyDefinitions_[key] = definition;
        }
    }

    void ApplyLegacyAlias(const std::string &alias, const std::string &definitionName)
    {
        const auto found = legacyDefinitions_.find(UpperCopy(definitionName));
        if (found == legacyDefinitions_.end() ||
            explicitAliasMetadata_.find(alias) != explicitAliasMetadata_.end())
            return;

        NumberedSound definition = found->second;
        const auto loaded = aliasDefinitions_.find(alias);
        if (loaded != aliasDefinitions_.end()) definition.path = loaded->second.path;
        aliasDefinitions_[alias] = std::move(definition);
    }

    void ApplyLegacyAliasMetadata()
    {
        struct AliasBinding
        {
            const char *alias;
            const char *definition;
        };
        static constexpr AliasBinding Aliases[] = {
            { "enemy_death", "PIG_DYING" },
            { "enemy_pain", "PIG_PAIN" },
            { "player_pain", "DUKE_LAND_HURT" },
            { "kick_fire", "KICK_HIT" },
            { "pistol_fire", "PISTOL_FIRE" },
            { "shotgun_fire", "SHOTGUN_FIRE" },
            { "chaingun_fire", "CHAINGUN_FIRE" },
            { "rpg_fire", "RPG_SHOOT" },
            { "pipebomb_throw", "PIPEBOMB_BOUNCE" },
            { "shrinker_fire", "SHRINKER_FIRE" },
            { "devastator_fire", "CAT_FIRE" },
            { "tripmine_place", "LASERTRIP_ONWALL" },
            { "freeze_fire", "CAT_FIRE" },
            { "expander_fire", "EXPANDERSHOOT" },
            { "bullet_impact", "PISTOL_BODYHIT" },
            { "explosion", "RPG_EXPLODE" }
        };
        for (const AliasBinding &binding : Aliases)
            ApplyLegacyAlias(binding.alias, binding.definition);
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
            NumberedSound definition;
            if (!(row >> name)) continue;
            if (!(row >> definition.path) || !IsSafeAssetPath(definition.path))
            {
                if (error) *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) +
                    " has an invalid alias or path";
                return false;
            }

            bool hasMetadata = false;
            std::string metadataError;
            if (!ParseMetadataFields(row, definition, hasMetadata, &metadataError))
            {
                if (error) *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) +
                    " has invalid sound metadata: " + metadataError;
                return false;
            }

            if (!LoadSoundAsset(name, definition.path, error))
            {
                if (error && !error->empty())
                    *error = "DUKE3D.SOUNDS line " + std::to_string(lineNumber) + ": " + *error;
                return false;
            }
            aliasDefinitions_[name] = definition;
            if (hasMetadata) explicitAliasMetadata_.insert(name);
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
        if (legacyDefinitions_.empty())
        {
            if (error) *error = "DUKE3D.SOUNDS is missing and USER.CON has no valid definesound entries";
            return false;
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
            const auto found = legacyDefinitions_.find(alias.definition);
            if (found == legacyDefinitions_.end())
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
            if (!LoadSoundAsset(alias.name, found->second.path, &soundError))
            {
                if (alias.required)
                {
                    if (error) *error = "legacy sound " + std::string(alias.definition) +
                        ": " + soundError;
                    return false;
                }
                continue;
            }
            aliasDefinitions_[alias.name] = found->second;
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
        {
            if (conMusicDefinitionsAvailable_)
            {
                if (error) error->clear();
                return true;
            }
            return LoadSharewareMusic(error);
        }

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

    static constexpr std::int32_t MaximumSoundInstances = 4;
    static constexpr std::int32_t DirectSoundVolume = 150;

    struct ActiveVoice
    {
        BuildVoiceHandle handle = 0;
        std::int32_t number = -1;
        std::string alias;
        std::int32_t owner = -1;
        NumberedSound definition;
        bool ambience = false;
        bool spriteOwned = false;
        bool positional = false;
        bool playerVoiceChannel = false;
        BuildVector3 position{};
        std::int32_t sector = -1;
        double attenuationRadius = 0.0;
        std::int32_t baseVolume = DirectSoundVolume;
    };

    struct SpriteSoundOwnerSlot
    {
        std::int32_t owner = -1;
        BuildVoiceHandle handle = 0;
    };

    struct SpriteSoundOwnerList
    {
        std::array<SpriteSoundOwnerSlot,
            static_cast<std::size_t>(MaximumSoundInstances)> slots{};
        std::size_t count = 0;
    };

    std::size_t GetSpriteSoundCount(std::int32_t number) const noexcept
    {
        const auto found = spriteSoundOwners_.find(number);
        return found == spriteSoundOwners_.end() ? 0 : found->second.count;
    }

    void CompleteSpriteSound(std::int32_t number) noexcept
    {
        const auto found = spriteSoundOwners_.find(number);
        if (found == spriteSoundOwners_.end() || found->second.count == 0)
            return;

        --found->second.count;
        found->second.slots[found->second.count] = {};
        if (found->second.count == 0)
            spriteSoundOwners_.erase(found);
    }

    std::int32_t PickPitch(const NumberedSound &definition)
    {
        const std::int32_t low = std::min(definition.pitchMin, definition.pitchMax);
        const std::int32_t high = std::max(definition.pitchMin, definition.pitchMax);
        if (high <= low) return low;
        const std::uint32_t range = static_cast<std::uint32_t>(high - low);
        return low + static_cast<std::int32_t>(random_() % range);
    }

    bool PrepareSpatialParams(const NumberedSound &definition, std::int32_t number,
                              const std::string &alias, const BuildVector3 &position,
                              std::int32_t sourceSector, double attenuationRadius,
                              bool ambience, BuildVoiceParams &params) const
    {
        if (!imports_ || !imports_->world) return false;
        const BuildCamera &camera = imports_->world->camera;
        const double dx = position.x - camera.position.x;
        const double dy = position.y - camera.position.y;
        const double dz = (position.z - camera.position.z) / 16.0;
        const double distance = std::sqrt(dx * dx + dy * dy + dz * dz);
        double rawDistance = distance;

        if (ambience && attenuationRadius > 0.0 &&
            (definition.flags & GlobalFlag) == 0 &&
            sourceSector >= 0 &&
            static_cast<std::size_t>(sourceSector) < imports_->world->sectors.size() &&
            (imports_->world->sectors[static_cast<std::size_t>(sourceSector)].lotag & 0xff) < 9)
        {
            rawDistance = distance * 16384.0 / (attenuationRadius + 1.0);
        }

        rawDistance += definition.volumeAdjustment;
        rawDistance = std::max(rawDistance, 0.0);

        if (rawDistance > 0.0 && !ambience && imports_->geometry &&
            camera.sector >= 0 && sourceSector >= 0 &&
            static_cast<std::size_t>(camera.sector) < imports_->world->sectors.size() &&
            static_cast<std::size_t>(sourceSector) < imports_->world->sectors.size())
        {
            BuildVector3 listenerEye = camera.position;
            BuildVector3 sourceEye = position;
            listenerEye.z -= 24.0 * 256.0;
            sourceEye.z -= 24.0 * 256.0;
            if (!imports_->geometry->CanSee(listenerEye, camera.sector, sourceEye, sourceSector))
                rawDistance += rawDistance / 32.0;
        }

        const bool explosion = number == 9 || number == 14 || number == 17 ||
            alias == "explosion";
        if (explosion) rawDistance = std::min(rawDistance, 6144.0);
        else if (rawDistance > 31444.0 && !ambience) return false;

        if ((definition.flags & GlobalFlag) != 0) rawDistance = 0.0;
        rawDistance = std::max(rawDistance, 105.0 * 64.0);

        const std::int32_t distanceUnits = static_cast<std::int32_t>(
            std::clamp(rawDistance / 64.0, 0.0, 255.0));
        const double bearing = std::atan2(dy, dx) * (2048.0 / 6.28318530717958647692);
        const std::int32_t relativeAngle = static_cast<std::int32_t>(std::lround(bearing)) - camera.angle;
        std::int32_t volume = 0;
        BuildAudio::ComputePan3D(relativeAngle, distanceUnits,
            volume, params.left, params.right);
        const std::int32_t baseVolume = std::min(params.volume, DirectSoundVolume);
        params.volume = volume * baseVolume / DirectSoundVolume;
        return true;
    }

    BuildVoiceHandle PlayDefinition(BuildSoundId sound, std::int32_t number,
                                    const std::string &alias,
                                    const NumberedSound &definition,
                                    BuildVoiceParams params,
                                    const BuildVector3 *position,
                                    std::int32_t sourceSector,
                                    double attenuationRadius,
                                    bool ambience,
                                    std::int32_t owner)
    {
        if (!audio_ || sound < 0 || !soundEnabled_) return 0;
        if (ambience && !ambienceEnabled_) return 0;
        if ((definition.flags & PlayerVoiceFlag) != 0 && !voicesEnabled_) return 0;
        if ((definition.flags & ParentalLockFlag) != 0 && parentalLock_) return 0;
        const bool spriteCall = position != nullptr;
        const bool spriteOwned = spriteCall &&
            (definition.flags & DukeTagFlag) == 0;
        const bool positional = spriteOwned;
        if (positional && (definition.flags & PlayerVoiceFlag) != 0)
        {
            for (const ActiveVoice &voice : activeVoices_)
                if (voice.playerVoiceChannel) return 0;
        }

        std::size_t matchingSpriteVoices = GetSpriteSoundCount(number);
        const auto matching = [number, &alias](const ActiveVoice &voice)
        {
            return number >= 0 ? voice.number == number :
                (!alias.empty() && voice.alias == alias);
        };
        if (number < 0)
        {
            for (const ActiveVoice &voice : activeVoices_)
                if (voice.spriteOwned && matching(voice)) ++matchingSpriteVoices;
        }

        // Every xyzsound call checks the existing owner count before playback.
        // DukeTag-flagged calls then use sound() and do not add a SoundOwner entry.
        if (spriteCall &&
            matchingSpriteVoices >= static_cast<std::size_t>(MaximumSoundInstances))
            return 0;

        if (spriteOwned && !ambience)
        {
            std::int32_t firstOwner = -1;
            if (number >= 0)
            {
                const auto found = spriteSoundOwners_.find(number);
                if (found != spriteSoundOwners_.end() && found->second.count > 0)
                    firstOwner = found->second.slots[0].owner;
            } else
            {
                const auto first = std::find_if(activeVoices_.begin(), activeVoices_.end(),
                    [&matching](const ActiveVoice &voice)
                    {
                        return voice.spriteOwned && matching(voice);
                    });
                if (first != activeVoices_.end())
                    firstOwner = first->owner;
            }

            if (firstOwner >= 0 &&
                (firstOwner == owner || matchingSpriteVoices > 1))
            {
                if (number >= 0)
                {
                    StopLatestSpriteNumbered(number);
                    matchingSpriteVoices = GetSpriteSoundCount(number);
                } else
                {
                    const auto latest = std::find_if(activeVoices_.rbegin(), activeVoices_.rend(),
                        [&matching](const ActiveVoice &voice)
                        {
                            return voice.spriteOwned && matching(voice);
                        });
                    if (latest != activeVoices_.rend())
                    {
                        StopVoice(latest->handle);
                        --matchingSpriteVoices;
                    }
                }
            }
        }

        if (spriteOwned && (definition.flags & LoopFlag) != 0 &&
            matchingSpriteVoices != 0) return 0;

        params.priority = std::max(params.priority, definition.priority);
        params.pitchCents += PickPitch(definition);
        if (positional && imports_ && imports_->world)
        {
            const BuildCamera &camera = imports_->world->camera;
            if (camera.sector >= 0 &&
                static_cast<std::size_t>(camera.sector) < imports_->world->sectors.size() &&
                imports_->world->sectors[static_cast<std::size_t>(camera.sector)].lotag == 2)
            {
                if (number == 9 || number == 14 || number == 17 || alias == "explosion")
                    params.pitchCents -= 1024;
                else if ((definition.flags & PlayerVoiceFlag) == 0)
                    params.pitchCents = -768;
            }
        }

        const std::int32_t baseVolume = std::min(params.volume, DirectSoundVolume);
        params.loop = params.loop || (definition.flags & LoopFlag) != 0;
        if (positional)
        {
            if (!PrepareSpatialParams(definition, number, alias, *position,
                    sourceSector, attenuationRadius, ambience, params))
                return 0;
        } else
        {
            params.volume = std::min(params.volume, DirectSoundVolume);
            params.left = 255;
            params.right = 255;
        }

        const BuildVoiceHandle handle = audio_->Play(sound, params);
        if (handle <= 0) return 0;

        ActiveVoice active;
        active.handle = handle;
        active.number = number;
        active.alias = alias;
        active.owner = spriteOwned ? owner : -1;
        active.definition = definition;
        active.ambience = ambience;
        active.spriteOwned = spriteOwned;
        active.positional = positional;
        active.playerVoiceChannel = positional &&
            (definition.flags & PlayerVoiceFlag) != 0;
        if (position) active.position = *position;
        active.sector = sourceSector;
        active.attenuationRadius = attenuationRadius;
        active.baseVolume = baseVolume;
        activeVoices_.push_back(std::move(active));
        if (spriteOwned && number >= 0)
        {
            SpriteSoundOwnerList &ownerList = spriteSoundOwners_[number];
            if (ownerList.count < ownerList.slots.size())
            {
                ownerList.slots[ownerList.count] = { owner, handle };
                ++ownerList.count;
            }
        }
        if (ambience) ambienceVoices_.push_back(handle);
        return handle;
    }

    const BuildGameImports *imports_ = nullptr;
    BuildAudio *audio_ = nullptr;
    BuildAudio::VoiceFinishedListenerId voiceFinishedListenerId_ = 0;
    BuildFileSystem *fileSystem_ = nullptr;
    const Duke3DPlutoRuntime *conRuntime_ = nullptr;
    std::unordered_map<std::string, BuildSoundId> sounds_;
    std::unordered_map<std::string, NumberedSound> aliasDefinitions_;
    std::unordered_map<std::string, NumberedSound> legacyDefinitions_;
    std::unordered_set<std::string> explicitAliasMetadata_;
    std::vector<ActiveVoice> activeVoices_;
    std::vector<BuildVoiceHandle> ambienceVoices_;
    std::unordered_map<std::int32_t, SpriteSoundOwnerList> spriteSoundOwners_;
    bool soundEnabled_ = true;
    bool musicEnabled_ = true;
    bool voicesEnabled_ = true;
    bool ambienceEnabled_ = true;
    bool parentalLock_ = false;
    std::unordered_map<std::int32_t, NumberedSound> numbered_;
    std::mt19937 random_{0xD3D3D3u};
    std::unordered_map<std::int32_t, BuildSoundId> numberedLoaded_;
    std::unordered_map<std::string, std::string> musicTracks_;
    bool musicManifestRequired_ = false;
    bool conMusicDefinitionsAvailable_ = false;
    std::uint32_t originalMaximumVoices_ = 0;
    bool hasOriginalMaximumVoices_ = false;
};
