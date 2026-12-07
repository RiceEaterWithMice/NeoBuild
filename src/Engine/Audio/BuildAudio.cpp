#include "BuildAudio.h"

#include "../Core/BuildEngineAPI.h"
#include "../Resources/BuildFileSystem.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <utility>

static constexpr double MinimumPitchRatio = 1.0 / 1024.0;
static constexpr double MaximumPitchRatio = 1024.0;
static constexpr std::uint32_t MaximumReverbDelayMs = 255;
static constexpr float ReverbFeedback = 0.4f;
static constexpr float ReverbMaximumWet = 0.6f;
static constexpr std::int32_t DefaultReverbDelayMs = 30;

static std::int32_t ClampI(std::int32_t value, std::int32_t low, std::int32_t high) noexcept
{
    return value < low ? low : (value > high ? high : value);
}

static double PitchCentsToRatio(std::int32_t cents) noexcept
{
    return std::clamp(std::pow(2.0, static_cast<double>(cents) / 1200.0),
                      MinimumPitchRatio, MaximumPitchRatio);
}

BuildAudio::BuildAudio() = default;

BuildAudio::~BuildAudio()
{
    Shutdown();
}

void BuildAudio::SetOptions(const BuildAudioOptions &options)
{
    if (initialized_) return;
    options_ = options;
    if (options_.mixRate == 0) options_.mixRate = 44100;
    if (options_.maxVoices == 0) options_.maxVoices = 32;
}

bool BuildAudio::ConfigureBackend(std::unique_ptr<BuildAudioBackend> backend)
{
    if (initialized_) return false;
    backend_ = std::move(backend);
    return true;
}

bool BuildAudio::Initialize(const BuildEngineImports &imports)
{
    if (initialized_) return true;
    if (!BuildModule::Initialize(imports)) return false;

    mixRate_ = options_.mixRate;
    music_.Initialize(mixRate_);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        reverbBuffer_.assign(static_cast<std::size_t>(MaximumReverbDelayMs + 1) * mixRate_ / 1000 * 2 + 2, 0.0f);
        reverbPosition_ = 0;
    }

    deviceOpen_ = false;
    paused_ = false;
    deviceError_.clear();
    if (!backend_) backend_ = std::make_unique<BuildNullAudioBackend>();

    std::string error;
    const bool real = std::string(backend_->GetName()) != "null";
    if (backend_->Open(mixRate_, [this](float *out, std::uint32_t frames) { Render(out, frames); }, &error))
    {
        deviceOpen_ = real;
        if (backend_->GetSampleRate() != 0 && backend_->GetSampleRate() != mixRate_)
            mixRate_ = backend_->GetSampleRate();
    } else
    {
        // A missing output device must not stop the engine from starting.
        deviceError_ = error;
        backend_ = std::make_unique<BuildNullAudioBackend>();
        backend_->Open(mixRate_, nullptr, nullptr);
    }
    if (backend_ && backend_->UsesNativeVoices())
    {
        std::lock_guard<std::mutex> lock(mutex_);
        SubmitBackendStateLocked();
    }
    return true;
}

void BuildAudio::Shutdown() noexcept
{
    if (!initialized_) return;
    // Closing the backend first guarantees the device thread is no longer
    // inside Render() while the voices are destroyed.
    if (backend_) backend_->Close();
    backend_.reset();
    deviceOpen_ = false;

    {
        std::lock_guard<std::mutex> lock(mutex_);
        voices_.clear();
        sounds_.clear();
        finished_.clear();
        renderFinished_.clear();
        finishedListeners_.clear();
        nextVoiceFinishedListenerId_ = 1;
        finishedCallback_ = nullptr;
        reverbBuffer_.clear();
        reverbPosition_ = 0;
    }
    paused_ = false;
    music_.Shutdown();
    BuildModule::Shutdown();
}

bool BuildAudio::IsDeviceOpen() const noexcept
{
    return deviceOpen_;
}

bool BuildAudio::UsesNativeVoiceBackend() const noexcept
{
    return deviceOpen_ && backend_ && backend_->UsesNativeVoices();
}

bool BuildAudio::HasEfxReverb() const noexcept
{
    return deviceOpen_ && backend_ && backend_->HasEfxReverb();
}

BuildSoundId BuildAudio::AddSound(BuildSound sound)
{
    if (sound.samples.empty() || (sound.channels != 1 && sound.channels != 2) || sound.sampleRate == 0)
        return -1;
    auto shared = std::make_shared<const BuildSound>(std::move(sound));

    std::lock_guard<std::mutex> lock(mutex_);
    for (std::size_t i = 0; i < sounds_.size(); ++i)
    {
        if (!sounds_[i])
        {
            sounds_[i] = std::move(shared);
            return static_cast<BuildSoundId>(i);
        }
    }
    sounds_.push_back(std::move(shared));
    return static_cast<BuildSoundId>(sounds_.size() - 1);
}

BuildSoundId BuildAudio::LoadSound(const std::uint8_t *data, std::size_t size, std::string *error)
{
    BuildSound sound;
    if (!BuildSoundDecoder::Decode(data, size, sound, error)) return -1;
    return AddSound(std::move(sound));
}

BuildSoundId BuildAudio::LoadSoundFile(const std::string &name, std::string *error)
{
    if (!imports_ || !imports_->fileSystem)
    {
        if (error) *error = "Audio module is not initialized";
        return -1;
    }
    std::vector<std::uint8_t> data;
    const std::filesystem::path path(name);
    if (!imports_->fileSystem->ReadFile(path, data) &&
        !imports_->fileSystem->ReadGroupEntry(path.filename().string(), data))
    {
        if (error) *error = "Unable to read sound file: " + name;
        return -1;
    }
    return LoadSound(data.data(), data.size(), error);
}

BuildSoundId BuildAudio::LoadRawSound(const std::uint8_t *data, std::size_t size, std::uint32_t sampleRate)
{
    BuildSound sound;
    if (!BuildSoundDecoder::FromRaw8(data, size, sampleRate, sound)) return -1;
    return AddSound(std::move(sound));
}

bool BuildAudio::UnloadSound(BuildSoundId id)
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (id < 0 || static_cast<std::size_t>(id) >= sounds_.size() || !sounds_[static_cast<std::size_t>(id)])
        return false;
    const BuildSound *target = sounds_[static_cast<std::size_t>(id)].get();
    for (Voice &voice : voices_)
    {
        if (!voice.stopping && voice.sound.get() == target) BeginStopLocked(voice);
    }
    sounds_[static_cast<std::size_t>(id)].reset();
    SubmitBackendStateLocked();
    return true;
}

std::shared_ptr<const BuildSound> BuildAudio::GetSound(BuildSoundId id) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (id < 0 || static_cast<std::size_t>(id) >= sounds_.size()) return nullptr;
    return sounds_[static_cast<std::size_t>(id)];
}

std::size_t BuildAudio::CountLiveVoicesLocked() const
{
    return static_cast<std::size_t>(std::count_if(voices_.begin(), voices_.end(),
        [](const Voice &voice) { return !voice.stopping; }));
}

BuildAudio::Voice *BuildAudio::FindStealCandidateLocked(std::int32_t priority)
{
    Voice *lowest = nullptr;
    for (Voice &voice : voices_)
    {
        if (voice.stopping) continue;
        if (!lowest || voice.priority < lowest->priority) lowest = &voice;
    }
    return (lowest && lowest->priority <= priority) ? lowest : nullptr;
}

BuildAudio::Voice *BuildAudio::FindVoiceLocked(BuildVoiceHandle handle)
{
    for (Voice &voice : voices_)
    {
        if (voice.handle == handle && !voice.stopping) return &voice;
    }
    return nullptr;
}

const BuildAudio::Voice *BuildAudio::FindVoiceLocked(BuildVoiceHandle handle) const
{
    for (const Voice &voice : voices_)
    {
        if (voice.handle == handle && !voice.stopping) return &voice;
    }
    return nullptr;
}

void BuildAudio::BeginStopLocked(Voice &voice)
{
    if (voice.stopping) return;
    voice.stopping = true;
    voice.targetLeft = 0.0f;
    voice.targetRight = 0.0f;
    finished_.push_back({ voice.handle, voice.userData });
}

void BuildAudio::RefreshGainsLocked()
{
    const float master = static_cast<float>(masterVolume_) / 255.0f;
    for (Voice &voice : voices_)
    {
        if (voice.stopping) continue;
        float left = static_cast<float>(voice.left) / 255.0f;
        float right = static_cast<float>(voice.right) / 255.0f;
        if (reverseStereo_) std::swap(left, right);
        const float common = master * static_cast<float>(voice.volume) / 255.0f;
        voice.targetLeft = common * left;
        voice.targetRight = common * right;
    }
}

BuildVoiceHandle BuildAudio::PlayLocked(BuildSoundId id, const BuildVoiceParams &params)
{
    if (id < 0 || static_cast<std::size_t>(id) >= sounds_.size() || !sounds_[static_cast<std::size_t>(id)])
        return -1;

    if (CountLiveVoicesLocked() >= options_.maxVoices)
    {
        Voice *victim = FindStealCandidateLocked(params.priority);
        if (!victim) return 0;
        BeginStopLocked(*victim);
    }

    Voice voice;
    voice.handle = nextHandle_++;
    if (nextHandle_ <= 0) nextHandle_ = 1;
    voice.sound = sounds_[static_cast<std::size_t>(id)];
    voice.volume = ClampI(params.volume, 0, 255);
    voice.left = ClampI(params.left, 0, 255);
    voice.right = ClampI(params.right, 0, 255);
    voice.priority = params.priority;
    voice.pitchRatio = PitchCentsToRatio(params.pitchCents);
    voice.userData = params.userData;

    const std::uint32_t frames = static_cast<std::uint32_t>(
        std::min<std::size_t>(voice.sound->FrameCount(), 0xFFFFFFFFu));
    voice.loop = params.loop;
    voice.loopEnd = (params.loopEndFrame == 0 || params.loopEndFrame > frames) ? frames : params.loopEndFrame;
    voice.loopStart = params.loopStartFrame < voice.loopEnd ? params.loopStartFrame : 0;
    // A sound shorter than two frames cannot loop meaningfully.
    if (voice.loopEnd <= voice.loopStart) voice.loop = false;

    const float master = static_cast<float>(masterVolume_) / 255.0f;
    float left = static_cast<float>(voice.left) / 255.0f;
    float right = static_cast<float>(voice.right) / 255.0f;
    if (reverseStereo_) std::swap(left, right);
    const float common = master * static_cast<float>(voice.volume) / 255.0f;
    voice.targetLeft = common * left;
    voice.targetRight = common * right;
    // Start at full gain so short effects keep their attack.
    voice.gainLeft = voice.targetLeft;
    voice.gainRight = voice.targetRight;

    const BuildVoiceHandle handle = voice.handle;
    voices_.push_back(std::move(voice));
    return handle;
}

BuildVoiceHandle BuildAudio::Play(BuildSoundId id, const BuildVoiceParams &params)
{
    std::lock_guard<std::mutex> lock(mutex_);
    const BuildVoiceHandle handle = PlayLocked(id, params);
    if (handle > 0) SubmitBackendStateLocked();
    return handle;
}

bool BuildAudio::Stop(BuildVoiceHandle handle)
{
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    BeginStopLocked(*voice);
    SubmitBackendStateLocked();
    return true;
}

void BuildAudio::StopAll()
{
    std::lock_guard<std::mutex> lock(mutex_);
    for (Voice &voice : voices_) BeginStopLocked(voice);
    SubmitBackendStateLocked();
}

void BuildAudio::Pause()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (paused_) return;
        paused_ = true;
        SubmitBackendStateLocked();
    }
    music_.Pause();
}

void BuildAudio::Resume()
{
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!paused_) return;
        paused_ = false;
        SubmitBackendStateLocked();
    }
    music_.Resume();
}

bool BuildAudio::IsPaused() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return paused_;
}

bool BuildAudio::IsActive(BuildVoiceHandle handle) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return FindVoiceLocked(handle) != nullptr;
}

std::uint32_t BuildAudio::GetActiveVoiceCount() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::uint32_t>(CountLiveVoicesLocked());
}

std::uint32_t BuildAudio::GetMaximumVoices() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return options_.maxVoices;
}

void BuildAudio::SetMaximumVoices(std::uint32_t maximumVoices)
{
    std::lock_guard<std::mutex> lock(mutex_);
    options_.maxVoices = maximumVoices;

    while (CountLiveVoicesLocked() > options_.maxVoices)
    {
        Voice *lowestPriority = nullptr;
        for (Voice &voice : voices_)
        {
            if (voice.stopping) continue;
            if (!lowestPriority || voice.priority < lowestPriority->priority)
                lowestPriority = &voice;
        }
        if (!lowestPriority) break;
        BeginStopLocked(*lowestPriority);
    }
    SubmitBackendStateLocked();
}

bool BuildAudio::IsVoiceAvailable(std::int32_t priority) const
{
    std::lock_guard<std::mutex> lock(mutex_);
    if (CountLiveVoicesLocked() < options_.maxVoices) return true;
    const Voice *lowest = nullptr;
    for (const Voice &voice : voices_)
    {
        if (voice.stopping) continue;
        if (!lowest || voice.priority < lowest->priority) lowest = &voice;
    }
    return lowest && lowest->priority <= priority;
}

bool BuildAudio::SetPan(BuildVoiceHandle handle, std::int32_t volume, std::int32_t left, std::int32_t right)
{
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->volume = ClampI(volume, 0, 255);
    voice->left = ClampI(left, 0, 255);
    voice->right = ClampI(right, 0, 255);
    RefreshGainsLocked();
    SubmitBackendStateLocked();
    return true;
}

bool BuildAudio::SetPitch(BuildVoiceHandle handle, std::int32_t cents)
{
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->pitchRatio = PitchCentsToRatio(cents);
    SubmitBackendStateLocked();
    return true;
}

bool BuildAudio::SetFrequency(BuildVoiceHandle handle, std::uint32_t hertz)
{
    if (hertz == 0) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->pitchRatio = std::clamp(static_cast<double>(hertz) / static_cast<double>(voice->sound->sampleRate),
                                   MinimumPitchRatio, MaximumPitchRatio);
    SubmitBackendStateLocked();
    return true;
}

void BuildAudio::ComputePan3D(std::int32_t angle, std::int32_t distance,
                              std::int32_t &volume, std::int32_t &left, std::int32_t &right) noexcept
{
    distance = ClampI(distance, 0, 255);
    const float distanceVolume = 1.0f - static_cast<float>(distance) / 255.0f;
    const float turn = static_cast<float>(angle & 2047) / 2048.0f;
    const float pan = std::sin(turn * 6.28318530718f);
    const float l = pan <= 0.0f ? 1.0f : 1.0f - pan;
    const float r = pan >= 0.0f ? 1.0f : 1.0f + pan;
    volume = ClampI(static_cast<std::int32_t>(255.0f * distanceVolume), 0, 255);
    left = ClampI(static_cast<std::int32_t>(255.0f * l), 0, 255);
    right = ClampI(static_cast<std::int32_t>(255.0f * r), 0, 255);
}

bool BuildAudio::Pan3D(BuildVoiceHandle handle, std::int32_t angle, std::int32_t distance)
{
    std::int32_t volume = 0, left = 0, right = 0;
    ComputePan3D(angle, distance, volume, left, right);
    return SetPan(handle, volume, left, right);
}

void BuildAudio::SetMasterVolume(std::int32_t volume)
{
    std::lock_guard<std::mutex> lock(mutex_);
    masterVolume_ = ClampI(volume, 0, 255);
    RefreshGainsLocked();
    SubmitBackendStateLocked();
}

std::int32_t BuildAudio::GetMasterVolume() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return masterVolume_;
}

void BuildAudio::SetReverseStereo(bool reverse)
{
    std::lock_guard<std::mutex> lock(mutex_);
    reverseStereo_ = reverse;
    RefreshGainsLocked();
    SubmitBackendStateLocked();
}

bool BuildAudio::GetReverseStereo() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return reverseStereo_;
}

void BuildAudio::SetReverb(std::int32_t amount)
{
    std::lock_guard<std::mutex> lock(mutex_);
    reverbAmount_ = ClampI(amount, 0, 255);
    SubmitBackendStateLocked();
}

std::int32_t BuildAudio::GetReverb() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return reverbAmount_;
}

void BuildAudio::SetReverbDelay(std::int32_t milliseconds)
{
    std::lock_guard<std::mutex> lock(mutex_);
    reverbDelayMs_ = ClampI(milliseconds, 0, static_cast<std::int32_t>(MaximumReverbDelayMs));
    SubmitBackendStateLocked();
}

std::int32_t BuildAudio::GetReverbDelay() const
{
    std::lock_guard<std::mutex> lock(mutex_);
    return reverbDelayMs_;
}

void BuildAudio::SetVoiceFinishedCallback(VoiceFinishedCallback callback)
{
    std::lock_guard<std::mutex> lock(mutex_);
    finishedCallback_ = std::move(callback);
}

BuildAudio::VoiceFinishedListenerId BuildAudio::AddVoiceFinishedListener(
    VoiceFinishedEventCallback callback)
{
    if (!callback) return 0;
    std::lock_guard<std::mutex> lock(mutex_);
    if (nextVoiceFinishedListenerId_ == 0) nextVoiceFinishedListenerId_ = 1;
    const VoiceFinishedListenerId listenerId = nextVoiceFinishedListenerId_++;
    if (nextVoiceFinishedListenerId_ == 0) nextVoiceFinishedListenerId_ = 1;
    finishedListeners_.push_back({ listenerId, std::move(callback) });
    return listenerId;
}

bool BuildAudio::RemoveVoiceFinishedListener(VoiceFinishedListenerId listenerId)
{
    if (listenerId == 0) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    const auto listener = std::find_if(finishedListeners_.begin(), finishedListeners_.end(),
        [listenerId](const VoiceFinishedListener &entry)
        {
            return entry.id == listenerId;
        });
    if (listener == finishedListeners_.end()) return false;
    finishedListeners_.erase(listener);
    return true;
}

void BuildAudio::SubmitBackendStateLocked()
{
    if (!backend_ || !backend_->UsesNativeVoices()) return;

    BuildAudioBackendState state;
    state.paused = paused_;
    state.reverbAmount = reverbAmount_;
    state.reverbDelayMs = reverbDelayMs_;
    state.voices.reserve(voices_.size());
    for (const Voice &voice : voices_)
    {
        if (voice.stopping || !voice.sound) continue;
        BuildAudioBackendVoice output;
        output.handle = voice.handle;
        output.sound = voice.sound;
        output.gainLeft = voice.targetLeft;
        output.gainRight = voice.targetRight;
        output.pitchRatio = static_cast<float>(voice.pitchRatio);
        output.loop = voice.loop;
        output.loopStartFrame = voice.loopStart;
        output.loopEndFrame = voice.loopEnd;
        state.voices.push_back(std::move(output));
    }
    backend_->SubmitVoiceState(state);
}

void BuildAudio::Update()
{
    std::vector<std::int32_t> completed;
    if (backend_ && backend_->UsesNativeVoices())
        backend_->CollectFinishedVoices(completed);

    std::vector<VoiceFinishedEvent> pending;
    VoiceFinishedCallback callback;
    std::vector<VoiceFinishedEventCallback> listeners;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        for (const std::int32_t handle : completed)
        {
            const auto voice = std::find_if(voices_.begin(), voices_.end(),
                [handle](const Voice &item) { return item.handle == handle; });
            if (voice == voices_.end()) continue;
            if (!voice->stopping)
                finished_.push_back({ voice->handle, voice->userData });
            voices_.erase(voice);
        }
        SubmitBackendStateLocked();
        pending.swap(finished_);
        if (!pending.empty())
        {
            callback = finishedCallback_;
            listeners.reserve(finishedListeners_.size());
            for (const VoiceFinishedListener &listener : finishedListeners_)
                listeners.push_back(listener.callback);
        }
    }
    // Callbacks run outside the lock so they may call back into the mixer.
    for (const VoiceFinishedEvent &event : pending)
    {
        if (callback) callback(event.userData);
        for (const VoiceFinishedEventCallback &listener : listeners)
            listener(event.handle, event.userData);
    }
}

void BuildAudio::RenderVoicesLocked(float *mix, std::uint32_t frames)
{
    constexpr float Normalize = 1.0f / 32768.0f;
    const double outputRate = static_cast<double>(mixRate_);
    renderFinished_.clear();

    for (Voice &voice : voices_)
    {
        const BuildSound &sound = *voice.sound;
        const std::int16_t *samples = sound.samples.data();
        const std::size_t frameCount = sound.FrameCount();
        const bool stereo = sound.channels == 2;
        const double step = (static_cast<double>(sound.sampleRate) / outputRate) * voice.pitchRatio;
        const float inverse = 1.0f / static_cast<float>(frames);
        const float deltaLeft = (voice.targetLeft - voice.gainLeft) * inverse;
        const float deltaRight = (voice.targetRight - voice.gainRight) * inverse;
        float gainLeft = voice.gainLeft;
        float gainRight = voice.gainRight;
        double position = voice.position;
        bool ended = false;
        std::uint32_t endedAtFrame = frames;

        for (std::uint32_t i = 0; i < frames; ++i)
        {
            std::size_t index = static_cast<std::size_t>(position);
            if (!voice.loop && index >= frameCount)
            {
                ended = true;
                endedAtFrame = i;
                break;
            }
            const float fraction = static_cast<float>(position - static_cast<double>(index));

            std::size_t next = index + 1;
            if (voice.loop)
            {
                if (next >= voice.loopEnd) next = voice.loopStart;
            } else if (next >= frameCount)
            {
                next = index;
            }

            float left, right;
            if (stereo)
            {
                const float l0 = static_cast<float>(samples[index * 2]);
                const float r0 = static_cast<float>(samples[index * 2 + 1]);
                const float l1 = static_cast<float>(samples[next * 2]);
                const float r1 = static_cast<float>(samples[next * 2 + 1]);
                left = (l0 + (l1 - l0) * fraction) * Normalize;
                right = (r0 + (r1 - r0) * fraction) * Normalize;
            } else
            {
                const float s0 = static_cast<float>(samples[index]);
                const float s1 = static_cast<float>(samples[next]);
                left = right = (s0 + (s1 - s0) * fraction) * Normalize;
            }

            mix[i * 2] += left * gainLeft;
            mix[i * 2 + 1] += right * gainRight;
            gainLeft += deltaLeft;
            gainRight += deltaRight;

            position += step;
            if (voice.loop && position >= static_cast<double>(voice.loopEnd))
            {
                const double length = static_cast<double>(voice.loopEnd - voice.loopStart);
                position = static_cast<double>(voice.loopStart) +
                           std::fmod(position - static_cast<double>(voice.loopStart), length);
            }
        }

        voice.position = position;
        voice.gainLeft = voice.targetLeft;
        voice.gainRight = voice.targetRight;
        if (ended && !voice.stopping)
        {
            voice.stopping = true;
            voice.targetLeft = voice.targetRight = 0.0f;
            voice.gainLeft = voice.gainRight = 0.0f;
            renderFinished_.push_back({ endedAtFrame, { voice.handle, voice.userData } });
        }
    }

    std::stable_sort(renderFinished_.begin(), renderFinished_.end(),
        [](const RenderFinishedVoice &left, const RenderFinishedVoice &right)
        {
            return left.frameOffset < right.frameOffset;
        });
    for (const RenderFinishedVoice &completion : renderFinished_)
        finished_.push_back(completion.event);

    // Stopping voices have faded for one full block and can be released.
    voices_.erase(std::remove_if(voices_.begin(), voices_.end(),
        [](const Voice &voice) { return voice.stopping; }), voices_.end());
}

void BuildAudio::ApplyReverbLocked(float *mix, std::uint32_t frames)
{
    if (reverbAmount_ <= 0 || reverbBuffer_.size() < 4) return;

    const std::size_t capacity = reverbBuffer_.size() / 2;
    const std::int32_t delayMs = reverbDelayMs_ > 0 ? reverbDelayMs_ : DefaultReverbDelayMs;
    std::size_t delay = static_cast<std::size_t>(delayMs) * mixRate_ / 1000;
    delay = std::clamp<std::size_t>(delay, 1, capacity - 1);
    const float wet = ReverbMaximumWet * static_cast<float>(reverbAmount_) / 255.0f;

    for (std::uint32_t i = 0; i < frames; ++i)
    {
        const std::size_t readFrame = (reverbPosition_ + capacity - delay) % capacity;
        const float delayedLeft = reverbBuffer_[readFrame * 2];
        const float delayedRight = reverbBuffer_[readFrame * 2 + 1];
        const float dryLeft = mix[i * 2];
        const float dryRight = mix[i * 2 + 1];
        reverbBuffer_[reverbPosition_ * 2] = dryLeft + delayedLeft * ReverbFeedback;
        reverbBuffer_[reverbPosition_ * 2 + 1] = dryRight + delayedRight * ReverbFeedback;
        mix[i * 2] = dryLeft + delayedLeft * wet;
        mix[i * 2 + 1] = dryRight + delayedRight * wet;
        reverbPosition_ = (reverbPosition_ + 1) % capacity;
    }
}

void BuildAudio::Render(float *interleavedStereo, std::uint32_t frames)
{
    if (!interleavedStereo || frames == 0) return;
    std::fill(interleavedStereo, interleavedStereo + static_cast<std::size_t>(frames) * 2, 0.0f);

    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (initialized_ && !paused_ && !(backend_ && backend_->UsesNativeVoices()))
        {
            RenderVoicesLocked(interleavedStereo, frames);
            ApplyReverbLocked(interleavedStereo, frames);
        }
    }
    music_.Render(interleavedStereo, frames);

    const std::size_t count = static_cast<std::size_t>(frames) * 2;
    for (std::size_t i = 0; i < count; ++i)
        interleavedStereo[i] = std::clamp(interleavedStereo[i], -1.0f, 1.0f);
}
