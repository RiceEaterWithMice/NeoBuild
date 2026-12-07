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
#include <utility>
#include <vector>

static void AppendU16(std::vector<std::uint8_t> &d, std::uint16_t v)
{
    d.push_back(static_cast<std::uint8_t>(v & 0xff));
    d.push_back(static_cast<std::uint8_t>(v >> 8));
}

static void AppendU32(std::vector<std::uint8_t> &d, std::uint32_t v)
{
    AppendU16(d, static_cast<std::uint16_t>(v & 0xffff));
    AppendU16(d, static_cast<std::uint16_t>(v >> 16));
}

static void AppendText(std::vector<std::uint8_t> &d, const char *text)
{
    while (*text) d.push_back(static_cast<std::uint8_t>(*text++));
}

static std::vector<std::uint8_t> MakeWav(std::uint16_t channels, std::uint16_t bits, std::uint32_t rate,
                                         const std::vector<std::uint8_t> &pcm, std::uint16_t tag = 1)
{
    std::vector<std::uint8_t> d;
    AppendText(d, "RIFF");
    AppendU32(d, static_cast<std::uint32_t>(36 + pcm.size()));
    AppendText(d, "WAVE");
    AppendText(d, "fmt ");
    AppendU32(d, 16);
    AppendU16(d, tag);
    AppendU16(d, channels);
    AppendU32(d, rate);
    AppendU32(d, rate * channels * (bits / 8));
    AppendU16(d, static_cast<std::uint16_t>(channels * (bits / 8)));
    AppendU16(d, bits);
    AppendText(d, "data");
    AppendU32(d, static_cast<std::uint32_t>(pcm.size()));
    d.insert(d.end(), pcm.begin(), pcm.end());
    return d;
}

static std::vector<std::uint8_t> MakeVocHeader()
{
    std::vector<std::uint8_t> d;
    AppendText(d, "Creative Voice File");
    d.push_back(0x1A);
    AppendU16(d, 26);
    AppendU16(d, 0x010A);
    AppendU16(d, 0x1129);
    return d;
}

static void AppendVocBlock(std::vector<std::uint8_t> &d, std::uint8_t type, const std::vector<std::uint8_t> &body)
{
    d.push_back(type);
    d.push_back(static_cast<std::uint8_t>(body.size() & 0xff));
    d.push_back(static_cast<std::uint8_t>((body.size() >> 8) & 0xff));
    d.push_back(static_cast<std::uint8_t>((body.size() >> 16) & 0xff));
    d.insert(d.end(), body.begin(), body.end());
}

static BuildSound ConstantSound(std::size_t frames, std::int16_t value, std::uint32_t rate = 44100)
{
    BuildSound sound;
    sound.channels = 1;
    sound.sampleRate = rate;
    sound.samples.assign(frames, value);
    return sound;
}

static bool Near(float a, float b, float tolerance = 1.0e-3f)
{
    return std::fabs(a - b) <= tolerance;
}

static void TestWavDecoding()
{
    std::string error;
    BuildSound sound;

    std::vector<std::uint8_t> pcm16;
    AppendU16(pcm16, 0x4000);
    AppendU16(pcm16, 0xC000);
    assert(BuildSoundDecoder::DecodeWav(MakeWav(1, 16, 22050, pcm16).data(), MakeWav(1, 16, 22050, pcm16).size(), sound, &error));
    assert(sound.channels == 1 && sound.sampleRate == 22050 && sound.samples.size() == 2);
    assert(sound.samples[0] == 0x4000 && sound.samples[1] == -16384);

    const std::vector<std::uint8_t> pcm8 = {128, 255, 0, 128};
    const auto stereo8 = MakeWav(2, 8, 11025, pcm8);
    assert(BuildSoundDecoder::Decode(stereo8.data(), stereo8.size(), sound, &error));
    assert(sound.channels == 2 && sound.FrameCount() == 2);
    assert(sound.samples[0] == 0 && sound.samples[1] == 127 * 256 && sound.samples[2] == -128 * 256);

    // Rejected inputs leave the output unchanged.
    const BuildSound before = sound;
    const auto adpcm = MakeWav(1, 16, 22050, pcm16, 2);
    assert(!BuildSoundDecoder::DecodeWav(adpcm.data(), adpcm.size(), sound, &error));
    assert(!BuildSoundDecoder::DecodeWav(stereo8.data(), 20, sound, &error));
    auto badAlign = MakeWav(1, 16, 22050, pcm16);
    badAlign[32] = 7;
    assert(!BuildSoundDecoder::DecodeWav(badAlign.data(), badAlign.size(), sound, &error));
    auto zeroRate = MakeWav(1, 16, 0, pcm16);
    assert(!BuildSoundDecoder::DecodeWav(zeroRate.data(), zeroRate.size(), sound, &error));
    assert(sound.samples == before.samples && sound.sampleRate == before.sampleRate);

    // A data chunk that claims more bytes than exist is clamped.
    auto lying = MakeWav(1, 16, 22050, pcm16);
    lying[40] = 0xFF; lying[41] = 0xFF; lying[42] = 0xFF; lying[43] = 0x7F;
    assert(BuildSoundDecoder::DecodeWav(lying.data(), lying.size(), sound, &error));
    assert(sound.samples.size() == 2);
}

static void TestVocDecoding()
{
    std::string error;
    BuildSound sound;

    // Type 1 block: time constant 156 -> 10000 Hz, 8-bit unsigned.
    auto voc = MakeVocHeader();
    AppendVocBlock(voc, 1, {156, 0, 128, 255, 0, 128});
    voc.push_back(0);
    assert(BuildSoundDecoder::Decode(voc.data(), voc.size(), sound, &error));
    assert(sound.channels == 1 && sound.sampleRate == 10000 && sound.samples.size() == 4);
    assert(sound.samples[1] == 127 * 256);

    // Type 9 block: 16-bit stereo at 22050 Hz, then a silence block.
    voc = MakeVocHeader();
    std::vector<std::uint8_t> body;
    AppendU32(body, 22050);
    body.push_back(16);
    body.push_back(2);
    AppendU16(body, 4);
    AppendU32(body, 0);
    AppendU16(body, 0x1000); AppendU16(body, 0x2000);
    AppendU16(body, 0x3000); AppendU16(body, 0x4000);
    AppendVocBlock(voc, 9, body);
    AppendVocBlock(voc, 3, {1, 0, 156}); // 2 frames of silence
    voc.push_back(0);
    assert(BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    assert(sound.channels == 2 && sound.sampleRate == 22050 && sound.FrameCount() == 4);
    assert(sound.samples[0] == 0x1000 && sound.samples[3] == 0x4000 && sound.samples[7] == 0);

    // Extended block makes the following type-1 block stereo.
    voc = MakeVocHeader();
    AppendVocBlock(voc, 8, {static_cast<std::uint8_t>(0x00), static_cast<std::uint8_t>(0xE0), 0, 1});
    AppendVocBlock(voc, 1, {0, 0, 128, 128, 255, 0});
    voc.push_back(0);
    assert(BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    assert(sound.channels == 2 && sound.FrameCount() == 2);

    // Truncated block and compressed data are rejected without reading past the end.
    voc = MakeVocHeader();
    AppendVocBlock(voc, 1, {156, 0, 1, 2, 3, 4});
    voc.resize(voc.size() - 3);
    assert(!BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
    voc = MakeVocHeader();
    AppendVocBlock(voc, 1, {156, 4, 1, 2, 3, 4});
    assert(!BuildSoundDecoder::DecodeVoc(voc.data(), voc.size(), sound, &error));
}

static void TestDecoderFuzz()
{
    std::uint32_t state = 12345;
    auto next = [&state]() { state = state * 1664525u + 1013904223u; return static_cast<std::uint8_t>(state >> 24); };
    const auto wav = MakeWav(1, 16, 22050, {0, 1, 2, 3, 4, 5, 6, 7});
    auto vocSeed = MakeVocHeader();
    AppendVocBlock(vocSeed, 1, {156, 0, 1, 2, 3, 4});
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

static BuildEngine &SharedEngine()
{
    static BuildEngine engine;
    return engine;
}

static void TestMixer()
{
    BuildEngine &engine = SharedEngine();
    BuildAudio audio;
    BuildAudioOptions options;
    options.maxVoices = 2;
    audio.SetOptions(options);
    assert(audio.Initialize(engine.GetImports()));
    assert(!audio.IsDeviceOpen());

    const BuildSoundId id = audio.AddSound(ConstantSound(1000, 16384));
    assert(id >= 0);
    std::vector<float> out(2048 * 2);

    BuildVoiceParams params;
    params.userData = 42;
    const BuildVoiceHandle handle = audio.Play(id, params);
    assert(handle > 0 && audio.IsActive(handle));
    audio.Render(out.data(), 256);
    for (int i = 0; i < 256 * 2; ++i) assert(Near(out[static_cast<std::size_t>(i)], 0.5f));

    // Natural end: delivered once through Update(), outside the audio call.
    int finishedCount = 0;
    std::uint64_t finishedData = 0;
    audio.SetVoiceFinishedCallback([&](std::uint64_t data) { ++finishedCount; finishedData = data; });
    audio.Render(out.data(), 1024);
    assert(!audio.IsActive(handle));
    assert(finishedCount == 0);
    audio.Update();
    assert(finishedCount == 1 && finishedData == 42);
    audio.Update();
    assert(finishedCount == 1);
    assert(out[(1000 - 256) * 2 + 2] == 0.0f);

    // Pan and reverse stereo.
    params.left = 255; params.right = 0; params.userData = 0;
    audio.Play(id, params);
    audio.Render(out.data(), 64);
    assert(Near(out[0], 0.5f) && out[1] == 0.0f);
    audio.StopAll();
    audio.Render(out.data(), 1024);
    audio.SetReverseStereo(true);
    audio.Play(id, params);
    audio.Render(out.data(), 64);
    assert(out[0] == 0.0f && Near(out[1], 0.5f));
    audio.SetReverseStereo(false);
    audio.StopAll();
    audio.Render(out.data(), 1024);

    // Master volume.
    audio.SetMasterVolume(0);
    params = BuildVoiceParams{};
    audio.Play(id, params);
    audio.Render(out.data(), 64);
    assert(out[0] == 0.0f);
    audio.SetMasterVolume(255);
    audio.StopAll();
    audio.Render(out.data(), 1024);

    // Pitch: +1200 cents plays twice as fast, so 1000 frames end after ~500 output frames.
    params = BuildVoiceParams{};
    params.pitchCents = 1200;
    const BuildVoiceHandle fast = audio.Play(id, params);
    audio.Render(out.data(), 400);
    assert(audio.IsActive(fast));
    audio.Render(out.data(), 200);
    assert(!audio.IsActive(fast));

    // Loop until stopped; stopping fades to silence without a click.
    params = BuildVoiceParams{};
    params.loop = true;
    params.userData = 7;
    const BuildVoiceHandle looped = audio.Play(id, params);
    for (int i = 0; i < 20; ++i) audio.Render(out.data(), 1024);
    assert(audio.IsActive(looped));
    audio.Update(); // drain callbacks queued by the earlier voices
    finishedCount = 0;
    assert(audio.Stop(looped));
    assert(!audio.IsActive(looped) && !audio.Stop(looped));
    audio.Render(out.data(), 512);
    assert(Near(out[511 * 2], 0.0f, 0.01f));
    audio.Render(out.data(), 512);
    for (int i = 0; i < 512 * 2; ++i) assert(out[static_cast<std::size_t>(i)] == 0.0f);
    audio.Update();
    assert(finishedCount == 1 && finishedData == 7);
    assert(audio.GetActiveVoiceCount() == 0);

    // Pausing the game freezes active effects without stopping their voices.
    const BuildSoundId pauseId = audio.AddSound(ConstantSound(2000, 16384));
    const BuildVoiceHandle pausedVoice = audio.Play(pauseId);
    audio.Render(out.data(), 64);
    audio.Pause();
    assert(audio.IsPaused() && audio.IsActive(pausedVoice));
    audio.Render(out.data(), 128);
    for (int i = 0; i < 128 * 2; ++i) assert(out[static_cast<std::size_t>(i)] == 0.0f);
    audio.Resume();
    assert(!audio.IsPaused() && audio.IsActive(pausedVoice));
    audio.Render(out.data(), 64);
    assert(Near(out[0], 0.5f));
    audio.StopAll();
    audio.Render(out.data(), 1024);

    // Voice limit and priority stealing (limit is 2).
    params = BuildVoiceParams{};
    params.priority = 0;
    const BuildVoiceHandle a = audio.Play(id, params);
    params.priority = 5;
    const BuildVoiceHandle b = audio.Play(id, params);
    assert(a > 0 && b > 0 && audio.GetActiveVoiceCount() == 2);
    assert(audio.IsVoiceAvailable(3) && !audio.IsVoiceAvailable(-1));
    params.priority = 3;
    const BuildVoiceHandle c = audio.Play(id, params);
    assert(c > 0 && !audio.IsActive(a) && audio.IsActive(b) && audio.IsActive(c));
    params.priority = 1;
    assert(audio.Play(id, params) == 0);
    assert(audio.Play(9999, params) < 0);
    audio.StopAll();
    audio.Render(out.data(), 1024);

    // Unloading a sound stops its voices.
    const BuildVoiceHandle doomed = audio.Play(id);
    assert(audio.UnloadSound(id));
    assert(!audio.IsActive(doomed) && !audio.UnloadSound(id) && audio.Play(id) < 0);
    audio.Render(out.data(), 1024);

    // 3D pan.
    std::int32_t volume = 0, left = 0, right = 0;
    BuildAudio::ComputePan3D(0, 0, volume, left, right);
    assert(volume == 255 && left == 255 && right == 255);
    BuildAudio::ComputePan3D(512, 0, volume, left, right);
    assert(left <= 1 && right == 255);
    BuildAudio::ComputePan3D(1536, 255, volume, left, right);
    assert(volume == 0 && left == 255 && right <= 1);

    audio.Shutdown();
}

static void TestVoiceFinishedListeners()
{
    BuildAudio audio;
    BuildAudioOptions options;
    options.maxVoices = 4;
    audio.SetOptions(options);
    assert(audio.Initialize(SharedEngine().GetImports()));

    const BuildSoundId longSound = audio.AddSound(ConstantSound(200, 8192));
    const BuildSoundId shortSound = audio.AddSound(ConstantSound(100, 8192));
    assert(longSound >= 0 && shortSound >= 0);

    std::vector<std::pair<BuildVoiceHandle, std::uint64_t>> completed;
    int legacyFinished = 0;
    audio.SetVoiceFinishedCallback([&legacyFinished](std::uint64_t)
    {
        ++legacyFinished;
    });
    const BuildAudio::VoiceFinishedListenerId listenerId =
        audio.AddVoiceFinishedListener([&completed](BuildVoiceHandle handle,
                                                    std::uint64_t userData)
        {
            completed.emplace_back(handle, userData);
        });
    int secondListenerCount = 0;
    const BuildAudio::VoiceFinishedListenerId secondListenerId =
        audio.AddVoiceFinishedListener([&secondListenerCount](BuildVoiceHandle, std::uint64_t)
        {
            ++secondListenerCount;
        });
    assert(listenerId != 0 && secondListenerId != 0);

    BuildVoiceParams longParams;
    longParams.userData = 11;
    BuildVoiceParams shortParams;
    shortParams.userData = 22;
    const BuildVoiceHandle longHandle = audio.Play(longSound, longParams);
    const BuildVoiceHandle shortHandle = audio.Play(shortSound, shortParams);
    assert(longHandle > 0 && shortHandle > 0);

    std::vector<float> output(256 * 2);
    audio.Render(output.data(), 256);
    assert(!audio.IsActive(longHandle) && !audio.IsActive(shortHandle));
    audio.Update();
    assert(completed.size() == 2 && completed[0].first == shortHandle &&
           completed[0].second == 22 && completed[1].first == longHandle &&
           completed[1].second == 11 && legacyFinished == 2 &&
           secondListenerCount == 2);

    assert(audio.RemoveVoiceFinishedListener(listenerId));
    assert(audio.RemoveVoiceFinishedListener(secondListenerId));
    assert(!audio.RemoveVoiceFinishedListener(listenerId));
    const BuildVoiceHandle stoppedHandle = audio.Play(shortSound);
    assert(stoppedHandle > 0 && audio.Stop(stoppedHandle));
    audio.Update();
    assert(completed.size() == 2 && legacyFinished == 3 && secondListenerCount == 2);
    audio.Shutdown();
}

static void TestReverbAndStereoSources()
{
    BuildAudio audio;
    assert(audio.Initialize(SharedEngine().GetImports()));
    std::vector<float> out(2000 * 2);

    BuildSound impulse = ConstantSound(4000, 0);
    impulse.samples[0] = 16384;
    const BuildSoundId id = audio.AddSound(impulse);
    audio.SetReverb(255);
    audio.SetReverbDelay(10);
    audio.Play(id);
    audio.Render(out.data(), 1000);
    assert(Near(out[0], 0.5f));
    assert(Near(out[441 * 2], 0.3f, 0.01f));
    assert(out[200 * 2] == 0.0f);

    BuildSound stereo;
    stereo.channels = 2;
    stereo.sampleRate = 44100;
    stereo.samples.assign(400, 0);
    for (std::size_t i = 0; i < 200; ++i) { stereo.samples[i * 2] = 16384; stereo.samples[i * 2 + 1] = -16384; }
    audio.SetReverb(0);
    audio.Play(audio.AddSound(stereo));
    audio.Render(out.data(), 64);
    assert(Near(out[0], 0.5f) && Near(out[1], -0.5f));
    audio.Shutdown();
}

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
    vlq(0); track.push_back(0xFF); track.push_back(0x51); track.push_back(3);
    track.push_back(0x07); track.push_back(0xA1); track.push_back(0x20); // 500000 us per quarter
    vlq(0); track.push_back(static_cast<std::uint8_t>(0xC0 | channel)); track.push_back(program);
    vlq(0); track.push_back(static_cast<std::uint8_t>(0x90 | channel)); track.push_back(note); track.push_back(100);
    vlq(static_cast<std::uint32_t>(96 * beats)); track.push_back(static_cast<std::uint8_t>(0x80 | channel)); track.push_back(note); track.push_back(0);
    vlq(0); track.push_back(0xFF); track.push_back(0x2F); track.push_back(0);

    std::vector<std::uint8_t> d;
    AppendText(d, "MThd");
    d.insert(d.end(), {0, 0, 0, 6, 0, 0, 0, 1, 0, 96});
    AppendText(d, "MTrk");
    d.insert(d.end(), {static_cast<std::uint8_t>(track.size() >> 24), static_cast<std::uint8_t>(track.size() >> 16),
                       static_cast<std::uint8_t>(track.size() >> 8), static_cast<std::uint8_t>(track.size())});
    d.insert(d.end(), track.begin(), track.end());
    return d;
}

static float RenderPeak(BuildMusic &music, std::uint32_t frames)
{
    std::vector<float> buffer(static_cast<std::size_t>(frames) * 2, 0.0f);
    music.Render(buffer.data(), frames);
    float peak = 0.0f;
    for (float v : buffer) peak = std::max(peak, std::fabs(v));
    return peak;
}

static void TestMusic()
{
    BuildMusic music;
    music.Initialize(44100);
#if !defined(BUILD_ENGINE_FLUIDSYNTH_DYNAMIC)
    if (!music.IsSynthAvailable())
    {
        std::cerr << "FluidSynth failed to initialize in a statically linked build\n";
        std::exit(EXIT_FAILURE);
    }
#endif
    const auto song = MakeMidi(0, 69, 0, 1);
    assert(BuildMusic::MeasureMidi(song.data(), song.size()) == song.size());
    assert(BuildMusic::MeasureMidi(song.data(), song.size() - 1) == 0);

    std::string error;
    std::string message;
    const bool hasSoundFont = music.EnableDefaultSoundFont({}, &message);
    if (!music.IsSynthAvailable())
    {
        assert(!music.Play(song.data(), song.size(), false, &error));
        assert(!error.empty());
        assert(RenderPeak(music, 11025) == 0.0f);
        return;
    }

    assert(music.IsUsingSoundFont() == hasSoundFont);
    assert(music.Play(song.data(), song.size(), false, &error));
    assert(music.IsPlaying());

    BuildAudio gameAudio;
    assert(gameAudio.Initialize(SharedEngine().GetImports()));
    BuildMusic &gameMusic = gameAudio.Music();
    assert(gameMusic.IsSynthAvailable());
    assert(gameMusic.Play(song.data(), song.size(), true, &error));
    gameAudio.Pause();
    assert(gameAudio.IsPaused());
    assert(gameMusic.IsPaused());
    gameAudio.Resume();
    assert(!gameAudio.IsPaused());
    assert(!gameMusic.IsPaused());
    gameAudio.Shutdown();

    const float firstPeak = RenderPeak(music, 11025);
    assert(hasSoundFont ? firstPeak > 0.01f : firstPeak == 0.0f);
    assert(music.GetPositionMilliseconds() >= 240 && music.GetPositionMilliseconds() <= 260);

    music.Pause();
    assert(music.IsPaused());
    RenderPeak(music, 22050);
    const auto pausedAt = music.GetPositionMilliseconds();
    RenderPeak(music, 4410);
    assert(music.GetPositionMilliseconds() == pausedAt);
    music.Resume();

    for (int i = 0; i < 6; ++i) RenderPeak(music, 11025);
    assert(!music.IsPlaying());
    if (!hasSoundFont) assert(RenderPeak(music, 4410) == 0.0f);

    assert(music.Play(song.data(), song.size(), true));
    float loopPeak = 0.0f;
    for (int i = 0; i < 12; ++i) loopPeak = std::max(loopPeak, RenderPeak(music, 11025));
    assert(music.IsPlaying());
    assert(hasSoundFont ? loopPeak > 0.01f : loopPeak == 0.0f);
    music.SetVolume(0);
    RenderPeak(music, 2048);
    assert(RenderPeak(music, 2048) == 0.0f);
    music.SetVolume(255);
    music.Stop();
    assert(!music.IsPlaying());

    const auto drums = MakeMidi(9, 38, 0, 1);
    assert(music.Play(drums.data(), drums.size(), false));
    const float drumPeak = RenderPeak(music, 4410);
    assert(hasSoundFont ? drumPeak > 0.0001f : drumPeak == 0.0f);
    const auto note = MakeMidi(0, 60, 120, 1);
    assert(music.Play(note.data(), note.size(), false));
    const float notePeak = RenderPeak(music, 4410);
    assert(hasSoundFont ? notePeak > 0.0001f : notePeak == 0.0f);

    assert(music.Play(song.data(), song.size(), true));
    auto truncated = song;
    truncated.resize(10);
    assert(!music.Play(truncated.data(), truncated.size(), false, &error));
    auto smpte = song;
    smpte[12] = 0xE7;
    assert(!music.Play(smpte.data(), smpte.size(), false, &error));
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
    music.Shutdown();
}

static void TestSoundFont()
{
    BuildMusic music;
    music.Initialize(44100);
    const auto song = MakeMidi(0, 60, 0, 1);
    std::string error;
    if (!music.IsSynthAvailable())
    {
        assert(!music.EnableSoundFont("/nonexistent/none.sf2", &error));
        assert(!music.Play(song.data(), song.size(), false, &error));
        assert(!error.empty());
        return;
    }

    // A missing bank never enables another synthesizer.
    assert(!music.EnableSoundFont("/nonexistent/none.sf2", &error));
    assert(!error.empty() && !music.IsUsingSoundFont());
    assert(music.Play(song.data(), song.size(), false));
    assert(RenderPeak(music, 11025) == 0.0f);

    std::string message;
    if (!music.EnableDefaultSoundFont({}, &message))
    {
        std::cout << "FluidSynth SoundFont path skipped: " << message << '\n';
        assert(RenderPeak(music, 4410) == 0.0f);
        return;
    }
    assert(music.IsUsingSoundFont());
    assert(music.Play(song.data(), song.size(), false));
    float peak = 0.0f;
    for (int i = 0; i < 4; ++i) peak = std::max(peak, RenderPeak(music, 11025));
    assert(peak > 0.01f);

    music.DisableSoundFont();
    assert(!music.IsUsingSoundFont());
    assert(music.Play(song.data(), song.size(), false));
    assert(RenderPeak(music, 4410) == 0.0f);
}

static void TestOpenALSoftDevice()
{
#if defined(_WIN32)
    _putenv_s("ALSOFT_DRIVERS", "null");
#else
    setenv("ALSOFT_DRIVERS", "null", 1);
#endif
    BuildAudio audio;
    assert(audio.ConfigureBackend(std::make_unique<BuildOpenALAudioBackend>()));
    assert(audio.Initialize(SharedEngine().GetImports()));
    if (!audio.IsDeviceOpen())
    {
        std::cout << "OpenAL Soft device test skipped: " << audio.GetDeviceError() << '\n';
        audio.Shutdown();
        return;
    }

    assert(audio.UsesNativeVoiceBackend());
    audio.SetReverb(192);
    audio.SetReverbDelay(45);
    if (!audio.HasEfxReverb())
        std::cout << "OpenAL Soft EFX is unavailable; native voices will play without reverb\n";

    int finished = 0;
    audio.SetVoiceFinishedCallback([&finished](std::uint64_t) { ++finished; });
    const BuildSoundId shortSound = audio.AddSound(ConstantSound(2205, 8000, 8000));
    const BuildSoundId loopSound = audio.AddSound(ConstantSound(5000, 4000, 8000));
    BuildSound stereoSound;
    stereoSound.channels = 2;
    stereoSound.sampleRate = 8000;
    stereoSound.samples.reserve(2205 * 2);
    for (std::size_t i = 0; i < 2205; ++i)
    {
        stereoSound.samples.push_back(1000);
        stereoSound.samples.push_back(-1000);
    }
    const BuildSoundId stereoSoundId = audio.AddSound(std::move(stereoSound));
    BuildVoiceParams loopParams;
    loopParams.loop = true;
    loopParams.loopStartFrame = 300;
    loopParams.loopEndFrame = 1800;
    loopParams.left = 180;
    loopParams.right = 255;
    loopParams.pitchCents = 150;
    const BuildVoiceHandle looping = audio.Play(loopSound, loopParams);
    const BuildVoiceHandle oneShot = audio.Play(shortSound);
    const BuildVoiceHandle stereo = audio.Play(stereoSoundId);
    assert(looping > 0 && oneShot > 0 && stereo > 0);
    assert(audio.SetPan(looping, 220, 128, 255));
    assert(audio.SetPitch(looping, -100));

    for (int i = 0; i < 200 && finished < 2; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        audio.Update();
    }
    assert(finished == 2);
    assert(!audio.IsActive(oneShot));
    assert(!audio.IsActive(stereo));
    assert(audio.IsActive(looping));

    assert(audio.Stop(looping));
    audio.Update();
    assert(finished == 3);
    audio.Shutdown();
}

#if defined(BUILD_ENGINE_HAS_SDL2)
static void TestSdlDevice()
{
#if defined(_WIN32)
    _putenv_s("SDL_AUDIODRIVER", "dummy");
#else
    setenv("SDL_AUDIODRIVER", "dummy", 1);
#endif
    BuildAudio audio;
    assert(audio.ConfigureBackend(std::make_unique<BuildSdlAudioBackend>()));
    assert(audio.Initialize(SharedEngine().GetImports()));
    assert(audio.IsDeviceOpen());

    int finished = 0;
    audio.SetVoiceFinishedCallback([&finished](std::uint64_t) { ++finished; });
    audio.Play(audio.AddSound(ConstantSound(2205, 8000)));

    // The dummy driver pulls audio on its own thread in real time.
    for (int i = 0; i < 200 && finished == 0; ++i)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
        audio.Update();
    }
    assert(finished == 1);
    audio.Shutdown();
}
#endif

int RunBuildAudioTests()
{
    TestWavDecoding();
    TestVocDecoding();
    TestDecoderFuzz();
    TestMixer();
    TestVoiceFinishedListeners();
    TestReverbAndStereoSources();
    TestMusic();
    TestSoundFont();
    TestOpenALSoftDevice();
#if defined(BUILD_ENGINE_HAS_SDL2)
    TestSdlDevice();
#endif
    std::cout << "BuildAudio tests passed\n";
    return 0;
}
