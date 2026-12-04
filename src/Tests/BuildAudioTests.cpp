/**
 * @file BuildAudioTests.cpp
 * @brief Tests audio setup, playback requests and backend behavior.
 */
#include <Core/BuildEngine.h>
#include <Audio/BuildAudio.h>
#include <Audio/BuildMusic.h>
#include <Audio/BuildSound.h>

#include <algorithm>
#undef NDEBUG
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <thread>
#include <vector>

/**
 * @brief Handles append u16 for this part of the project.
 * @param d The d value used by this operation.
 * @param v The v value used by this operation.
 */
static void AppendU16(std::vector<std::uint8_t> &d, std::uint16_t v)
{
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    d.push_back(static_cast<std::uint8_t>(v & 0xff));
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    d.push_back(static_cast<std::uint8_t>(v >> 8));
}

/**
 * @brief Handles append u32 for this part of the project.
 * @param d The d value used by this operation.
 * @param v The v value used by this operation.
 */
static void AppendU32(std::vector<std::uint8_t> &d, std::uint32_t v)
{
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, static_cast<std::uint16_t>(v & 0xffff));
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, static_cast<std::uint16_t>(v >> 16));
}

/**
 * @brief Handles append text for this part of the project.
 * @param d The d value used by this operation.
 * @param text The text value used by this operation.
 */
static void AppendText(std::vector<std::uint8_t> &d, const char *text)
{
    while (*text) d.push_back(static_cast<std::uint8_t>(*text++));
}

/**
 * @brief Handles make wav for this part of the project.
 * @param channels The channels value used by this operation.
 * @param bits The bits value used by this operation.
 * @param rate The rate value used by this operation.
 * @param pcm The pcm value used by this operation.
 * @param tag The tag value used by this operation.
 * @return The make wav value.
 */
static std::vector<std::uint8_t> MakeWav(std::uint16_t channels, std::uint16_t bits, std::uint32_t rate,
                                         const std::vector<std::uint8_t> &pcm, std::uint16_t tag = 1)
{
    std::vector<std::uint8_t> d;
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "RIFF");
    /**
     * @brief Handles append u32 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(d, static_cast<std::uint32_t>(36 + pcm.size()));
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "WAVE");
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "fmt ");
    /**
     * @brief Handles append u32 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(d, 16);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @param tag The tag value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, tag);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @param channels The channels value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, channels);
    /**
     * @brief Handles append u32 for this part of the project.
     * @param d The d value used by this operation.
     * @param rate The rate value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(d, rate);
    /**
     * @brief Handles append u32 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(d, rate * channels * (bits / 8));
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, static_cast<std::uint16_t>(channels * (bits / 8)));
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @param bits The bits value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, bits);
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "data");
    /**
     * @brief Handles append u32 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(d, static_cast<std::uint32_t>(pcm.size()));
    /**
     * @brief Handles insert for this part of the project.
     * @return The insert value.
     */
    d.insert(d.end(), pcm.begin(), pcm.end());
    return d;
}

/**
 * @brief Handles make voc header for this part of the project.
 * @return The make voc header value.
 */
static std::vector<std::uint8_t> MakeVocHeader()
{
    std::vector<std::uint8_t> d;
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "Creative Voice File");
    /**
     * @brief Handles push_back for this part of the project.
     * @param x1A The x1 a value used by this operation.
     * @return The push_back value.
     */
    d.push_back(0x1A);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, 26);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @param x010A The x010 a value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, 0x010A);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param d The d value used by this operation.
     * @param x1129 The x1129 value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(d, 0x1129);
    return d;
}

/**
 * @brief Handles append voc block for this part of the project.
 * @param d The d value used by this operation.
 * @param type The type value used by this operation.
 * @param body The body value used by this operation.
 */
static void AppendVocBlock(std::vector<std::uint8_t> &d, std::uint8_t type, const std::vector<std::uint8_t> &body)
{
    /**
     * @brief Handles push_back for this part of the project.
     * @param type The type value used by this operation.
     * @return The push_back value.
     */
    d.push_back(type);
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    d.push_back(static_cast<std::uint8_t>(body.size() & 0xff));
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    d.push_back(static_cast<std::uint8_t>((body.size() >> 8) & 0xff));
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    d.push_back(static_cast<std::uint8_t>((body.size() >> 16) & 0xff));
    /**
     * @brief Handles insert for this part of the project.
     * @return The insert value.
     */
    d.insert(d.end(), body.begin(), body.end());
}

/**
 * @brief Handles constant sound for this part of the project.
 * @param frames The frames value used by this operation.
 * @param value Value to set or check.
 * @param rate The rate value used by this operation.
 * @return The constant sound value.
 */
static BuildSound ConstantSound(std::size_t frames, std::int16_t value, std::uint32_t rate = 44100)
{
    BuildSound sound;
    sound.channels = 1;
    sound.sampleRate = rate;
    /**
     * @brief Handles assign for this part of the project.
     * @param frames The frames value used by this operation.
     * @param value Value to set or check.
     * @return The assign value.
     */
    sound.samples.assign(frames, value);
    return sound;
}

/**
 * @brief Handles near for this part of the project.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param tolerance The tolerance value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool Near(float a, float b, float tolerance = 1.0e-3f)
{
    return std::fabs(a - b) <= tolerance;
}

/**
 * @brief Handles test wav decoding for this part of the project.
 */
static void TestWavDecoding()
{
    std::string error;
    BuildSound sound;

    std::vector<std::uint8_t> pcm16;
    /**
     * @brief Handles append u16 for this part of the project.
     * @param pcm16 The pcm16 value used by this operation.
     * @param x4000 The x4000 value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(pcm16, 0x4000);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param pcm16 The pcm16 value used by this operation.
     * @param xC000 The x c000 value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(pcm16, 0xC000);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::DecodeWav(MakeWav(1, 16, 22050, pcm16).data(), MakeWav(1, 16, 22050, pcm16).size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param channels The channels value used by this operation.
     * @return The assert value.
     */
    assert(sound.channels == 1 && sound.sampleRate == 22050 && sound.samples.size() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param samples The samples value used by this operation.
     * @return The assert value.
     */
    assert(sound.samples[0] == 0x4000 && sound.samples[1] == -16384);

    const std::vector<std::uint8_t> pcm8 = {128, 255, 0, 128};
    const auto stereo8 = MakeWav(2, 8, 11025, pcm8);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::Decode(stereo8.data(), stereo8.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param channels The channels value used by this operation.
     * @return The assert value.
     */
    assert(sound.channels == 2 && sound.FrameCount() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @param samples The samples value used by this operation.
     * @return The assert value.
     */
    assert(sound.samples[0] == 0 && sound.samples[1] == 127 * 256 && sound.samples[2] == -128 * 256);

    // Rejected inputs leave the output unchanged.
    const BuildSound before = sound;
    const auto adpcm = MakeWav(1, 16, 22050, pcm16, 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeWav(adpcm.data(), adpcm.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeWav(stereo8.data(), 20, sound, &error));
    auto badAlign = MakeWav(1, 16, 22050, pcm16);
    badAlign[32] = 7;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeWav(badAlign.data(), badAlign.size(), sound, &error));
    auto zeroRate = MakeWav(1, 16, 0, pcm16);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeWav(zeroRate.data(), zeroRate.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param samples The samples value used by this operation.
     * @return The assert value.
     */
    assert(sound.samples == before.samples && sound.sampleRate == before.sampleRate);

    // A data chunk that claims more bytes than exist is clamped.
    auto lying = MakeWav(1, 16, 22050, pcm16);
    lying[40] = 0xFF; lying[41] = 0xFF; lying[42] = 0xFF; lying[43] = 0x7F;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::DecodeWav(lying.data(), lying.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(sound.samples.size() == 2);
}

/**
 * @brief Handles test voc decoding for this part of the project.
 */
static void TestVocDecoding()
{
    std::string error;
    BuildSound sound;

    // Type 1 block: time constant 156 -> 10000 Hz, 8-bit unsigned.
    auto voc = MakeVocHeader();
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 1, {156, 0, 128, 255, 0, 128});
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    voc.push_back(0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::Decode(voc.data(), voc.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param channels The channels value used by this operation.
     * @return The assert value.
     */
    assert(sound.channels == 1 && sound.sampleRate == 10000 && sound.samples.size() == 4);
    /**
     * @brief Handles assert for this part of the project.
     * @param samples The samples value used by this operation.
     * @return The assert value.
     */
    assert(sound.samples[1] == 127 * 256);

    // Type 9 block: 16-bit stereo at 22050 Hz, then a silence block.
    voc = MakeVocHeader();
    std::vector<std::uint8_t> body;
    /**
     * @brief Handles append u32 for this part of the project.
     * @param body The body value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(body, 22050);
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    body.push_back(16);
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    body.push_back(2);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param body The body value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(body, 4);
    /**
     * @brief Handles append u32 for this part of the project.
     * @param body The body value used by this operation.
     * @return The append u32 value.
     */
    AppendU32(body, 0);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param body The body value used by this operation.
     * @param x1000 The x1000 value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(body, 0x1000); AppendU16(body, 0x2000);
    /**
     * @brief Handles append u16 for this part of the project.
     * @param body The body value used by this operation.
     * @param x3000 The x3000 value used by this operation.
     * @return The append u16 value.
     */
    AppendU16(body, 0x3000); AppendU16(body, 0x4000);
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @param body The body value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 9, body);
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 3, {1, 0, 156}); // 2 frames of silence
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    voc.push_back(0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param channels The channels value used by this operation.
     * @return The assert value.
     */
    assert(sound.channels == 2 && sound.sampleRate == 22050 && sound.FrameCount() == 4);
    /**
     * @brief Handles assert for this part of the project.
     * @param samples The samples value used by this operation.
     * @return The assert value.
     */
    assert(sound.samples[0] == 0x1000 && sound.samples[3] == 0x4000 && sound.samples[7] == 0);

    // Extended block makes the following type-1 block stereo.
    voc = MakeVocHeader();
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 8, {static_cast<std::uint8_t>(0x00), static_cast<std::uint8_t>(0xE0), 0, 1});
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 1, {0, 0, 128, 128, 255, 0});
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    voc.push_back(0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @param channels The channels value used by this operation.
     * @return The assert value.
     */
    assert(sound.channels == 2 && sound.FrameCount() == 2);

    // Truncated block and compressed data are rejected without reading past the end.
    voc = MakeVocHeader();
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 1, {156, 0, 1, 2, 3, 4});
    /**
     * @brief Handles resize for this part of the project.
     * @return The resize value.
     */
    voc.resize(voc.size() - 3);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    voc = MakeVocHeader();
    /**
     * @brief Handles append voc block for this part of the project.
     * @param voc The voc value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(voc, 1, {156, 4, 1, 2, 3, 4});
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
}

/**
 * @brief Handles test decoder fuzz for this part of the project.
 */
static void TestDecoderFuzz()
{
    std::uint32_t state = 12345;
    auto next = [&state]() { state = state * 1664525u + 1013904223u; return static_cast<std::uint8_t>(state >> 24); };
    const auto wav = MakeWav(1, 16, 22050, {0, 1, 2, 3, 4, 5, 6, 7});
    auto vocSeed = MakeVocHeader();
    /**
     * @brief Handles append voc block for this part of the project.
     * @param vocSeed The voc seed value used by this operation.
     * @return The append voc block value.
     */
    AppendVocBlock(vocSeed, 1, {156, 0, 1, 2, 3, 4});
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    vocSeed.push_back(0);
    BuildSound sound;
    for (int i = 0; i < 4000; ++i)
    {
        std::vector<std::uint8_t> data = (i & 1) ? wav : vocSeed;
        const int mutations = 1 + (next() % 6);
        for (int m = 0; m < mutations; ++m) data[next() % data.size()] = next();
        if (next() % 4 == 0) data.resize(next() % data.size());
        BuildSoundDecoder::Decode(data.data(), data.size(), sound);
    }
}

/**
 * @brief Handles shared engine for this part of the project.
 * @return The shared engine value.
 */
static BuildEngine &SharedEngine()
{
    static BuildEngine engine;
    return engine;
}

/**
 * @brief Handles test mixer for this part of the project.
 */
static void TestMixer()
{
    BuildEngine &engine = SharedEngine();
    BuildAudio audio;
    BuildAudioOptions options;
    options.maxVoices = 2;
    /**
     * @brief Sets the options to the value supplied by the caller.
     * @param options The options value used by this operation.
     * @return The set options value.
     */
    audio.SetOptions(options);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Initialize(engine.GetImports()));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!audio.IsDeviceOpen());

    const BuildSoundId id = audio.AddSound(ConstantSound(1000, 16384));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(id >= 0);
    /**
     * @brief Handles out for this part of the project.
     * @return The out value.
     */
    std::vector<float> out(2048 * 2);

    BuildVoiceParams params;
    params.userData = 42;
    const BuildVoiceHandle handle = audio.Play(id, params);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(handle > 0 && audio.IsActive(handle));
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 256);
    for (int i = 0; i < 256 * 2; ++i) assert(Near(out[static_cast<std::size_t>(i)], 0.5f));

    // Natural end: delivered once through Update(), outside the audio call.
    int finishedCount = 0;
    std::uint64_t finishedData = 0;
    /**
     * @brief Sets the voice finished callback to the value supplied by the caller.
     * @param finishedData The finished data value used by this operation.
     * @return The set voice finished callback value.
     */
    audio.SetVoiceFinishedCallback([&](std::uint64_t data) { ++finishedCount; finishedData = data; });
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!audio.IsActive(handle));
    /**
     * @brief Handles assert for this part of the project.
     * @param finishedCount The finished count value used by this operation.
     * @return The assert value.
     */
    assert(finishedCount == 0);
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    audio.Update();
    /**
     * @brief Handles assert for this part of the project.
     * @param finishedCount The finished count value used by this operation.
     * @return The assert value.
     */
    assert(finishedCount == 1 && finishedData == 42);
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    audio.Update();
    /**
     * @brief Handles assert for this part of the project.
     * @param finishedCount The finished count value used by this operation.
     * @return The assert value.
     */
    assert(finishedCount == 1);
    /**
     * @brief Handles assert for this part of the project.
     * @param out The out value used by this operation.
     * @return The assert value.
     */
    assert(out[(1000 - 256) * 2 + 2] == 0.0f);

    // Pan and reverse stereo.
    params.left = 255; params.right = 0; params.userData = 0;
    /**
     * @brief Handles play for this part of the project.
     * @param id The id value used by this operation.
     * @param params The params value used by this operation.
     * @return The play value.
     */
    audio.Play(id, params);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 64);
    /**
     * @brief Handles assert for this part of the project.
     * @param out The out value used by this operation.
     * @return The assert value.
     */
    assert(Near(out[0], 0.5f) && out[1] == 0.0f);
    /**
     * @brief Handles stop all for this part of the project.
     * @return The stop all value.
     */
    audio.StopAll();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);
    /**
     * @brief Sets the reverse stereo to the value supplied by the caller.
     * @param true The true value used by this operation.
     * @return The set reverse stereo value.
     */
    audio.SetReverseStereo(true);
    /**
     * @brief Handles play for this part of the project.
     * @param id The id value used by this operation.
     * @param params The params value used by this operation.
     * @return The play value.
     */
    audio.Play(id, params);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 64);
    /**
     * @brief Handles assert for this part of the project.
     * @param out The out value used by this operation.
     * @return The assert value.
     */
    assert(out[0] == 0.0f && Near(out[1], 0.5f));
    /**
     * @brief Sets the reverse stereo to the value supplied by the caller.
     * @param false The false value used by this operation.
     * @return The set reverse stereo value.
     */
    audio.SetReverseStereo(false);
    /**
     * @brief Handles stop all for this part of the project.
     * @return The stop all value.
     */
    audio.StopAll();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);

    // Master volume.
    /**
     * @brief Sets the master volume to the value supplied by the caller.
     * @return The set master volume value.
     */
    audio.SetMasterVolume(0);
    params = BuildVoiceParams{};
    /**
     * @brief Handles play for this part of the project.
     * @param id The id value used by this operation.
     * @param params The params value used by this operation.
     * @return The play value.
     */
    audio.Play(id, params);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 64);
    /**
     * @brief Handles assert for this part of the project.
     * @param out The out value used by this operation.
     * @return The assert value.
     */
    assert(out[0] == 0.0f);
    /**
     * @brief Sets the master volume to the value supplied by the caller.
     * @return The set master volume value.
     */
    audio.SetMasterVolume(255);
    /**
     * @brief Handles stop all for this part of the project.
     * @return The stop all value.
     */
    audio.StopAll();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);

    // Pitch: +1200 cents plays twice as fast, so 1000 frames end after ~500 output frames.
    params = BuildVoiceParams{};
    params.pitchCents = 1200;
    const BuildVoiceHandle fast = audio.Play(id, params);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 400);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.IsActive(fast));
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 200);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!audio.IsActive(fast));

    // Loop until stopped; stopping fades to silence without a click.
    params = BuildVoiceParams{};
    params.loop = true;
    params.userData = 7;
    const BuildVoiceHandle looped = audio.Play(id, params);
    for (int i = 0; i < 20; ++i) audio.Render(out.data(), 1024);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.IsActive(looped));
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    audio.Update(); // drain callbacks queued by the earlier voices
    finishedCount = 0;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Stop(looped));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!audio.IsActive(looped) && !audio.Stop(looped));
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 512);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Near(out[511 * 2], 0.0f, 0.01f));
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 512);
    for (int i = 0; i < 512 * 2; ++i) assert(out[static_cast<std::size_t>(i)] == 0.0f);
    /**
     * @brief Updates this object's state using the elapsed time.
     * @return The update value.
     */
    audio.Update();
    /**
     * @brief Handles assert for this part of the project.
     * @param finishedCount The finished count value used by this operation.
     * @return The assert value.
     */
    assert(finishedCount == 1 && finishedData == 7);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.GetActiveVoiceCount() == 0);

    // Voice limit and priority stealing (limit is 2).
    params = BuildVoiceParams{};
    params.priority = 0;
    const BuildVoiceHandle a = audio.Play(id, params);
    params.priority = 5;
    const BuildVoiceHandle b = audio.Play(id, params);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(a > 0 && b > 0 && audio.GetActiveVoiceCount() == 2);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.IsVoiceAvailable(3) && !audio.IsVoiceAvailable(-1));
    params.priority = 3;
    const BuildVoiceHandle c = audio.Play(id, params);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(c > 0 && !audio.IsActive(a) && audio.IsActive(b) && audio.IsActive(c));
    params.priority = 1;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Play(id, params) == 0);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Play(9999, params) < 0);
    /**
     * @brief Handles stop all for this part of the project.
     * @return The stop all value.
     */
    audio.StopAll();
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);

    // Unloading a sound stops its voices.
    const BuildVoiceHandle doomed = audio.Play(id);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.UnloadSound(id));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!audio.IsActive(doomed) && !audio.UnloadSound(id) && audio.Play(id) < 0);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1024);

    // 3D pan.
    std::int32_t volume = 0, left = 0, right = 0;
    BuildAudio::ComputePan3D(0, 0, volume, left, right);
    /**
     * @brief Handles assert for this part of the project.
     * @param volume The volume value used by this operation.
     * @return The assert value.
     */
    assert(volume == 255 && left == 255 && right == 255);
    BuildAudio::ComputePan3D(512, 0, volume, left, right);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(left <= 1 && right == 255);
    BuildAudio::ComputePan3D(1536, 255, volume, left, right);
    /**
     * @brief Handles assert for this part of the project.
     * @param volume The volume value used by this operation.
     * @return The assert value.
     */
    assert(volume == 0 && left == 255 && right <= 1);

    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    audio.Shutdown();
}

/**
 * @brief Handles test reverb and stereo sources for this part of the project.
 */
static void TestReverbAndStereoSources()
{
    BuildAudio audio;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Initialize(SharedEngine().GetImports()));
    /**
     * @brief Handles out for this part of the project.
     * @return The out value.
     */
    std::vector<float> out(2000 * 2);

    BuildSound impulse = ConstantSound(4000, 0);
    impulse.samples[0] = 16384;
    const BuildSoundId id = audio.AddSound(impulse);
    /**
     * @brief Sets the reverb to the value supplied by the caller.
     * @return The set reverb value.
     */
    audio.SetReverb(255);
    /**
     * @brief Sets the reverb delay to the value supplied by the caller.
     * @return The set reverb delay value.
     */
    audio.SetReverbDelay(10);
    /**
     * @brief Handles play for this part of the project.
     * @param id The id value used by this operation.
     * @return The play value.
     */
    audio.Play(id);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 1000);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Near(out[0], 0.5f));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Near(out[441 * 2], 0.3f, 0.01f));
    /**
     * @brief Handles assert for this part of the project.
     * @param out The out value used by this operation.
     * @return The assert value.
     */
    assert(out[200 * 2] == 0.0f);

    BuildSound stereo;
    stereo.channels = 2;
    stereo.sampleRate = 44100;
    /**
     * @brief Handles assign for this part of the project.
     * @return The assign value.
     */
    stereo.samples.assign(400, 0);
    for (std::size_t i = 0; i < 200; ++i) { stereo.samples[i * 2] = 16384; stereo.samples[i * 2 + 1] = -16384; }
    /**
     * @brief Sets the reverb to the value supplied by the caller.
     * @return The set reverb value.
     */
    audio.SetReverb(0);
    /**
     * @brief Handles play for this part of the project.
     * @return The play value.
     */
    audio.Play(audio.AddSound(stereo));
    /**
     * @brief Draws this object's visible content for the current frame.
     * @return The render value.
     */
    audio.Render(out.data(), 64);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(Near(out[0], 0.5f) && Near(out[1], -0.5f));
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    audio.Shutdown();
}

/**
 * @brief Handles make midi for this part of the project.
 * @param channel The channel value used by this operation.
 * @param note The note value used by this operation.
 * @param program The program value used by this operation.
 * @param beats The beats value used by this operation.
 * @return The make midi value.
 */
static std::vector<std::uint8_t> MakeMidi(std::uint8_t channel, std::uint8_t note, std::uint8_t program, int beats)
{
    std::vector<std::uint8_t> track;
    auto vlq = [&track](std::uint32_t v)
    {
        std::uint8_t bytes[4];
        int n = 0;
        bytes[n++] = v & 0x7F;
        while ((v >>= 7) != 0) bytes[n++] = static_cast<std::uint8_t>((v & 0x7F) | 0x80);
        while (n > 0) track.push_back(bytes[--n]);
    };
    /**
     * @brief Handles vlq for this part of the project.
     * @return The vlq value.
     */
    vlq(0); track.push_back(0xFF); track.push_back(0x51); track.push_back(3);
    /**
     * @brief Handles push_back for this part of the project.
     * @param x07 The x07 value used by this operation.
     * @return The push_back value.
     */
    track.push_back(0x07); track.push_back(0xA1); track.push_back(0x20); // 500000 us per quarter
    /**
     * @brief Handles vlq for this part of the project.
     * @return The vlq value.
     */
    vlq(0); track.push_back(static_cast<std::uint8_t>(0xC0 | channel)); track.push_back(program);
    /**
     * @brief Handles vlq for this part of the project.
     * @return The vlq value.
     */
    vlq(0); track.push_back(static_cast<std::uint8_t>(0x90 | channel)); track.push_back(note); track.push_back(100);
    /**
     * @brief Handles vlq for this part of the project.
     * @return The vlq value.
     */
    vlq(static_cast<std::uint32_t>(96 * beats)); track.push_back(static_cast<std::uint8_t>(0x80 | channel)); track.push_back(note); track.push_back(0);
    /**
     * @brief Handles vlq for this part of the project.
     * @return The vlq value.
     */
    vlq(0); track.push_back(0xFF); track.push_back(0x2F); track.push_back(0);

    std::vector<std::uint8_t> d;
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "MThd");
    /**
     * @brief Handles insert for this part of the project.
     * @return The insert value.
     */
    d.insert(d.end(), {0, 0, 0, 6, 0, 0, 0, 1, 0, 96});
    /**
     * @brief Handles append text for this part of the project.
     * @param d The d value used by this operation.
     * @return The append text value.
     */
    AppendText(d, "MTrk");
    /**
     * @brief Handles insert for this part of the project.
     * @return The insert value.
     */
    d.insert(d.end(), {static_cast<std::uint8_t>(track.size() >> 24), static_cast<std::uint8_t>(track.size() >> 16),
                       static_cast<std::uint8_t>(track.size() >> 8), static_cast<std::uint8_t>(track.size())});
    /**
     * @brief Handles insert for this part of the project.
     * @return The insert value.
     */
    d.insert(d.end(), track.begin(), track.end());
    return d;
}

/**
 * @brief Handles render peak for this part of the project.
 * @param music The music value used by this operation.
 * @param frames The frames value used by this operation.
 * @return The render peak value.
 */
static float RenderPeak(BuildMusic &music, std::uint32_t frames)
{
    /**
     * @brief Handles buffer for this part of the project.
     * @param f The f value used by this operation.
     * @return The buffer value.
     */
    std::vector<float> buffer(static_cast<std::size_t>(frames) * 2, 0.0f);
    /**
     * @brief Draws this object's visible content for the current frame.
     * @param frames The frames value used by this operation.
     * @return The render value.
     */
    music.Render(buffer.data(), frames);
    float peak = 0.0f;
    for (float v : buffer) peak = std::max(peak, std::fabs(v));
    return peak;
}

/**
 * @brief Handles test music for this part of the project.
 */
static void TestMusic()
{
    BuildMusic music;
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @return The initialize value.
     */
    music.Initialize(44100);
#if !defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    if (!music.IsSynthAvailable())
    {
        std::cerr << "FluidSynth failed to initialize in a statically linked build\n";
        std::exit(EXIT_FAILURE);
    }
#endif
    const auto song = MakeMidi(0, 69, 0, 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildMusic::MeasureMidi(song.data(), song.size()) == song.size());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(BuildMusic::MeasureMidi(song.data(), song.size() - 1) == 0);

    std::string error;
    std::string message;
    const bool hasSoundFont = music.EnableDefaultSoundFont({}, &message);
    if (!music.IsSynthAvailable())
    {
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!music.Play(song.data(), song.size(), false, &error));
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!error.empty());
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(RenderPeak(music, 11025) == 0.0f);
        return;
    }

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsUsingSoundFont() == hasSoundFont);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), false, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsPlaying());
    const float firstPeak = RenderPeak(music, 11025);
    /**
     * @brief Handles assert for this part of the project.
     * @param firstPeak The first peak value used by this operation.
     * @return The assert value.
     */
    assert(hasSoundFont ? firstPeak > 0.01f : firstPeak == 0.0f);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.GetPositionMilliseconds() >= 240 && music.GetPositionMilliseconds() <= 260);

    /**
     * @brief Handles pause for this part of the project.
     * @return The pause value.
     */
    music.Pause();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsPaused());
    /**
     * @brief Handles render peak for this part of the project.
     * @param music The music value used by this operation.
     * @return The render peak value.
     */
    RenderPeak(music, 22050);
    const auto pausedAt = music.GetPositionMilliseconds();
    /**
     * @brief Handles render peak for this part of the project.
     * @param music The music value used by this operation.
     * @return The render peak value.
     */
    RenderPeak(music, 4410);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.GetPositionMilliseconds() == pausedAt);
    /**
     * @brief Handles resume for this part of the project.
     * @return The resume value.
     */
    music.Resume();

    for (int i = 0; i < 6; ++i) RenderPeak(music, 11025);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.IsPlaying());
    if (!hasSoundFont) assert(RenderPeak(music, 4410) == 0.0f);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), true));
    float loopPeak = 0.0f;
    for (int i = 0; i < 12; ++i) loopPeak = std::max(loopPeak, RenderPeak(music, 11025));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsPlaying());
    /**
     * @brief Handles assert for this part of the project.
     * @param loopPeak The loop peak value used by this operation.
     * @return The assert value.
     */
    assert(hasSoundFont ? loopPeak > 0.01f : loopPeak == 0.0f);
    /**
     * @brief Sets the volume to the value supplied by the caller.
     * @return The set volume value.
     */
    music.SetVolume(0);
    /**
     * @brief Handles render peak for this part of the project.
     * @param music The music value used by this operation.
     * @return The render peak value.
     */
    RenderPeak(music, 2048);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(RenderPeak(music, 2048) == 0.0f);
    /**
     * @brief Sets the volume to the value supplied by the caller.
     * @return The set volume value.
     */
    music.SetVolume(255);
    /**
     * @brief Stops the current action and clears its active state.
     * @return The stop value.
     */
    music.Stop();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.IsPlaying());

    const auto drums = MakeMidi(9, 38, 0, 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(drums.data(), drums.size(), false));
    const float drumPeak = RenderPeak(music, 4410);
    /**
     * @brief Handles assert for this part of the project.
     * @param drumPeak The drum peak value used by this operation.
     * @return The assert value.
     */
    assert(hasSoundFont ? drumPeak > 0.0001f : drumPeak == 0.0f);
    const auto note = MakeMidi(0, 60, 120, 1);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(note.data(), note.size(), false));
    const float notePeak = RenderPeak(music, 4410);
    /**
     * @brief Handles assert for this part of the project.
     * @param notePeak The note peak value used by this operation.
     * @return The assert value.
     */
    assert(hasSoundFont ? notePeak > 0.0001f : notePeak == 0.0f);

    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), true));
    auto truncated = song;
    /**
     * @brief Handles resize for this part of the project.
     * @return The resize value.
     */
    truncated.resize(10);
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.Play(truncated.data(), truncated.size(), false, &error));
    auto smpte = song;
    smpte[12] = 0xE7;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.Play(smpte.data(), smpte.size(), false, &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsPlaying());

    std::uint32_t state = 99;
    for (int i = 0; i < 3000; ++i)
    {
        auto data = song;
        for (int m = 0; m < 4; ++m)
        {
            state = state * 1664525u + 1013904223u;
            data[(state >> 8) % data.size()] = static_cast<std::uint8_t>(state >> 24);
        }
        if ((state & 7u) == 0) data.resize((state >> 4) % data.size());
        if (music.Play(data.data(), data.size(), (state & 1u) != 0)) RenderPeak(music, 512);
    }
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    music.Shutdown();
}

/**
 * @brief Handles test sound font for this part of the project.
 */
static void TestSoundFont()
{
    BuildMusic music;
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @return The initialize value.
     */
    music.Initialize(44100);
    const auto song = MakeMidi(0, 60, 0, 1);
    std::string error;
    if (!music.IsSynthAvailable())
    {
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!music.EnableSoundFont("/nonexistent/none.sf2", &error));
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!music.Play(song.data(), song.size(), false, &error));
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(!error.empty());
        return;
    }

    // A missing bank never enables another synthesizer.
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.EnableSoundFont("/nonexistent/none.sf2", &error));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!error.empty() && !music.IsUsingSoundFont());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), false));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(RenderPeak(music, 11025) == 0.0f);

    std::string message;
    if (!music.EnableDefaultSoundFont({}, &message))
    {
        std::cout << "FluidSynth SoundFont path skipped: " << message << '\n';
        /**
         * @brief Handles assert for this part of the project.
         * @return The assert value.
         */
        assert(RenderPeak(music, 4410) == 0.0f);
        return;
    }
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.IsUsingSoundFont());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), false));
    float peak = 0.0f;
    for (int i = 0; i < 4; ++i) peak = std::max(peak, RenderPeak(music, 11025));
    /**
     * @brief Handles assert for this part of the project.
     * @param f The f value used by this operation.
     * @return The assert value.
     */
    assert(peak > 0.01f);

    /**
     * @brief Handles disable sound font for this part of the project.
     * @return The disable sound font value.
     */
    music.DisableSoundFont();
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(!music.IsUsingSoundFont());
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(music.Play(song.data(), song.size(), false));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(RenderPeak(music, 4410) == 0.0f);
}

#if defined(BUILD_ENGINE_HAS_SDL2)
/**
 * @brief Handles test sdl device for this part of the project.
 */
static void TestSdlDevice()
{
#if defined(_WIN32)
    /**
     * @brief Handles _putenv_s for this part of the project.
     * @return The _putenv_s value.
     */
    _putenv_s("SDL_AUDIODRIVER", "dummy");
#else
    /**
     * @brief Handles setenv for this part of the project.
     * @return The setenv value.
     */
    setenv("SDL_AUDIODRIVER", "dummy", 1);
#endif
    BuildAudio audio;
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.ConfigureBackend(std::make_unique<BuildSdlAudioBackend>()));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.Initialize(SharedEngine().GetImports()));
    /**
     * @brief Handles assert for this part of the project.
     * @return The assert value.
     */
    assert(audio.IsDeviceOpen());

    int finished = 0;
    /**
     * @brief Sets the voice finished callback to the value supplied by the caller.
     * @return The set voice finished callback value.
     */
    audio.SetVoiceFinishedCallback([&finished](std::uint64_t) { ++finished; });
    /**
     * @brief Handles play for this part of the project.
     * @return The play value.
     */
    audio.Play(audio.AddSound(ConstantSound(2205, 8000)));

    // The dummy driver pulls audio on its own thread in real time.
    for (int i = 0; i < 200 && finished == 0; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        /**
         * @brief Updates this object's state using the elapsed time.
         * @return The update value.
         */
        audio.Update();
    }
    /**
     * @brief Handles assert for this part of the project.
     * @param finished The finished value used by this operation.
     * @return The assert value.
     */
    assert(finished == 1);
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    audio.Shutdown();
}
#endif

/**
 * @brief Handles run build audio tests for this part of the project.
 * @return The run build audio tests value.
 */
int RunBuildAudioTests()
{
    /**
     * @brief Handles test wav decoding for this part of the project.
     * @return The test wav decoding value.
     */
    TestWavDecoding();
    /**
     * @brief Handles test voc decoding for this part of the project.
     * @return The test voc decoding value.
     */
    TestVocDecoding();
    /**
     * @brief Handles test decoder fuzz for this part of the project.
     * @return The test decoder fuzz value.
     */
    TestDecoderFuzz();
    /**
     * @brief Handles test mixer for this part of the project.
     * @return The test mixer value.
     */
    TestMixer();
    /**
     * @brief Handles test reverb and stereo sources for this part of the project.
     * @return The test reverb and stereo sources value.
     */
    TestReverbAndStereoSources();
    /**
     * @brief Handles test music for this part of the project.
     * @return The test music value.
     */
    TestMusic();
    /**
     * @brief Handles test sound font for this part of the project.
     * @return The test sound font value.
     */
    TestSoundFont();
#if defined(BUILD_ENGINE_HAS_SDL2)
    /**
     * @brief Handles test sdl device for this part of the project.
     * @return The test sdl device value.
     */
    TestSdlDevice();
#endif
    std::cout << "BuildAudio tests passed\n";
    return 0;
}
