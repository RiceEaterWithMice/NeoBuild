/**
 * @file KenBuildSound.cpp
 * @brief Loads and plays the sound effects used by the KenBuild game module.
 */
#include "KenBuildSound.h"

#include <Audio/BuildAudio.h>
#include <Assets/BuildAssetManager.h>
#include <Core/BuildWorld.h>

#include <algorithm>
#include <cctype>
#include <cmath>

namespace
{
constexpr std::int32_t MaximumWaves = 256; // MAXWAVES in the original sound code
constexpr std::uint32_t MaximumWaveBytes = 16u * 1024u * 1024u;
constexpr std::uint32_t SourceRate = 11025;
constexpr std::int32_t ReferenceFrequency = 4096;
constexpr double SilentDistance = 16384.0; // map units at which a sound is inaudible

std::string Upper(std::string text)
{
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
    return text;
}

bool ReadI32(const std::uint8_t *data, std::size_t size, std::size_t &offset, std::int32_t &value)
{
    if (offset > size || size - offset < 4) return false;
    value = static_cast<std::int32_t>(static_cast<std::uint32_t>(data[offset]) | (static_cast<std::uint32_t>(data[offset + 1]) << 8) |
                                      (static_cast<std::uint32_t>(data[offset + 2]) << 16) | (static_cast<std::uint32_t>(data[offset + 3]) << 24));
    offset += 4;
    return true;
}
} // namespace

bool KenBuildSound::ParseBank(const std::uint8_t *data, std::size_t size, std::vector<Wave> &waves)
{

    waves.clear();
    if (!data) return false;

    std::size_t offset = 0;
    std::int32_t version = 0;
    std::int32_t count = 0;
    if (!ReadI32(data, size, offset, version) || version != 0) return false;
    if (!ReadI32(data, size, offset, count) || count < 0 || count > MaximumWaves) return false;


    struct Header { char name[17]; std::int32_t length, repeatStart, repeatLength, fineTune; };

    std::vector<Header> headers(static_cast<std::size_t>(count));
    std::uint64_t total = 0;
    for (Header &header : headers)
    {
        if (size - offset < 16) return false;
        std::copy(data + offset, data + offset + 16, header.name);
        header.name[16] = '\0';
        offset += 16;
        if (!ReadI32(data, size, offset, header.length) || !ReadI32(data, size, offset, header.repeatStart) ||

            !ReadI32(data, size, offset, header.repeatLength) || !ReadI32(data, size, offset, header.fineTune))
            return false;
        if (header.length < 0 || header.repeatStart < 0 || header.repeatLength < 0) return false;
        total += static_cast<std::uint32_t>(header.length);
        if (total > MaximumWaveBytes) return false;
    }
    if (size - offset < total) return false;


    waves.reserve(headers.size());
    for (const Header &header : headers)
    {
        Wave wave;
        wave.name = Upper(std::string(header.name)); // stops at the first NUL
        // Entries are padded with spaces to 16 characters.
        while (!wave.name.empty() && wave.name.back() == ' ') wave.name.pop_back();

        wave.samples.assign(data + offset, data + offset + static_cast<std::size_t>(header.length));
        wave.repeatStart = static_cast<std::uint32_t>(header.repeatStart);
        wave.repeatLength = static_cast<std::uint32_t>(header.repeatLength);
        wave.fineTune = header.fineTune;
        offset += static_cast<std::size_t>(header.length);

        waves.push_back(std::move(wave));
    }
    return true;
}

std::size_t KenBuildSound::Initialize(const BuildGameImports &imports)
{

    Shutdown();
    imports_ = &imports;
    if (!imports.audio || !imports.assets) return 0;

    std::vector<std::uint8_t> data;
    if (!imports.assets->ReadAsset("waves.kwv", data)) return 0;

    std::vector<Wave> waves;
    if (!ParseBank(data.data(), data.size(), waves)) return 0;

    for (const Wave &wave : waves)
    {
        if (wave.name.empty() || wave.samples.empty()) continue;
        const std::int32_t id = imports.audio->LoadRawSound(wave.samples.data(), wave.samples.size(), SourceRate);
        // When a name appears twice the original searched from the end, so the later entry wins.
        if (id >= 0) ids_[wave.name] = id;
    }
    return ids_.size();
}

void KenBuildSound::Shutdown() noexcept
{
    if (imports_ && imports_->audio)
    {

        imports_->audio->StopAll();
        for (const auto &entry : ids_) imports_->audio->UnloadSound(entry.second);
    }

    ids_.clear();
    imports_ = nullptr;
}

std::int32_t KenBuildSound::Find(const std::string &name) const
{
    const std::string key = Upper(name);
    auto found = ids_.find(key);
    if (found == ids_.end())
    {
        // The bank keeps the extension, but accept a bare name too.
        found = ids_.find(key + ".WAV");
        if (found == ids_.end()) return -1;
    }
    return found->second;
}

bool KenBuildSound::Has(const std::string &name) const
{
    return Find(name) >= 0;
}

std::int32_t KenBuildSound::Jitter(std::int32_t mask)
{
    random_ = random_ * 1664525u + 1013904223u;
    return static_cast<std::int32_t>((random_ >> 16) & static_cast<std::uint32_t>(mask));
}

void KenBuildSound::PlayLocal(const std::string &name, std::int32_t frequency, std::int32_t volume)
{
    if (!imports_ || !imports_->audio || frequency <= 0 || volume <= 0) return;
    const std::int32_t sound = Find(name);
    if (sound < 0) return;

    BuildVoiceParams params;
    params.volume = std::clamp(volume, 0, 256) * 255 / 256;
    params.pitchCents = static_cast<std::int32_t>(std::lround(1200.0 * std::log2(static_cast<double>(frequency) / ReferenceFrequency)));

    imports_->audio->Play(sound, params);
}

void KenBuildSound::Play(const std::string &name, std::int32_t frequency, std::int32_t volume, double x, double y)
{
    if (!imports_ || !imports_->audio || !imports_->world || frequency <= 0 || volume <= 0) return;
    const std::int32_t sound = Find(name);
    if (sound < 0) return;

    const BuildCamera &camera = imports_->world->camera;
    const double dx = x - camera.position.x;
    const double dy = y - camera.position.y;
    const double distance = std::hypot(dx, dy);
    if (distance >= SilentDistance) return;

    // BUILD angles: 2048 per turn, 0 along +x, 512 along +y (to the right of a
    // viewer facing +x because map y grows downward).
    const double bearing = std::atan2(dy, dx) * 1024.0 / 3.14159265358979323846;
    const std::int32_t relative = static_cast<std::int32_t>(std::lround(bearing)) - camera.angle;

    std::int32_t attenuated = 0, left = 0, right = 0;
    BuildAudio::ComputePan3D(relative, static_cast<std::int32_t>(distance * 255.0 / SilentDistance), attenuated, left, right);

    BuildVoiceParams params;
    params.volume = std::clamp(volume, 0, 256) * attenuated / 256;
    params.left = left;
    params.right = right;
    params.pitchCents = static_cast<std::int32_t>(std::lround(1200.0 * std::log2(static_cast<double>(frequency) / ReferenceFrequency)));
    if (params.volume <= 0) return;

    imports_->audio->Play(sound, params);
}
