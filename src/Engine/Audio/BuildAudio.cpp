/**
 * @file BuildAudio.cpp
 * @brief Coordinates sound playback and music through the engine audio backend.
 */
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

/**
 * @brief Handles clamp i for this part of NeoBuild.
 * @param value The value value used by this operation.
 * @param low The low value used by this operation.
 * @param high The high value used by this operation.
 * @return The clamp i value.
 */
static std::int32_t ClampI(std::int32_t value, std::int32_t low, std::int32_t high) noexcept
{
    return value < low ? low : (value > high ? high : value);
}

/**
 * @brief Handles pitch cents to ratio for this part of NeoBuild.
 * @param cents The cents value used by this operation.
 * @return The pitch cents to ratio value.
 */
static double PitchCentsToRatio(std::int32_t cents) noexcept
{
    return std::clamp(std::pow(2.0, static_cast<double>(cents) / 1200.0),
                      MinimumPitchRatio, MaximumPitchRatio);
}

BuildAudio::BuildAudio() = default;

/**
 * @brief Handles ~build audio for this part of NeoBuild.
 * @return The ~build audio value.
 */
BuildAudio::~BuildAudio()
{
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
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
    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param mixRate_ The mix rate_ value used by this operation.
     * @return The initialize value.
     */
    music_.Initialize(mixRate_);

    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        /**
         * @brief Handles assign for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @return The assign value.
         */
        reverbBuffer_.assign(static_cast<std::size_t>(MaximumReverbDelayMs + 1) * mixRate_ / 1000 * 2 + 2, 0.0f);
        reverbPosition_ = 0;
    }

    deviceOpen_ = false;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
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
        /**
         * @brief Handles open for this part of NeoBuild.
         * @param mixRate_ The mix rate_ value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The open value.
         */
        backend_->Open(mixRate_, nullptr, nullptr);
    }
    return true;
}

void BuildAudio::Shutdown() noexcept
{
    if (!initialized_) return;
    // Closing the backend first guarantees the device thread is no longer
    // inside Render() while the voices are destroyed.
    if (backend_) backend_->Close();
    /**
     * @brief Handles reset for this part of NeoBuild.
     * @return The reset value.
     */
    backend_.reset();
    deviceOpen_ = false;

    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        voices_.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        sounds_.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        finished_.clear();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        reverbBuffer_.clear();
        reverbPosition_ = 0;
    }
    finishedCallback_ = nullptr;
    /**
     * @brief Releases this object's resources and clears its active state.
     * @return The shutdown value.
     */
    music_.Shutdown();
    BuildModule::Shutdown();
}

bool BuildAudio::IsDeviceOpen() const noexcept
{
    return deviceOpen_;
}

BuildSoundId BuildAudio::AddSound(BuildSound sound)
{
    if (sound.samples.empty() || (sound.channels != 1 && sound.channels != 2) || sound.sampleRate == 0)
        return -1;
    auto shared = std::make_shared<const BuildSound>(std::move(sound));

    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    for (std::size_t i = 0; i < sounds_.size(); ++i)
    {
        if (!sounds_[i])
        {
            sounds_[i] = std::move(shared);
            return static_cast<BuildSoundId>(i);
        }
    }
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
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
    /**
     * @brief Handles path for this part of NeoBuild.
     * @param name Name of the item to find.
     * @return The path value.
     */
    const std::filesystem::path path(name);
    if (!imports_->fileSystem->ReadFile(path, data) &&
        /**
         * @brief Handles read group entry for this part of NeoBuild.
         * @param data Data buffer used by this operation.
         * @return The read group entry value.
         */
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
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (id < 0 || static_cast<std::size_t>(id) >= sounds_.size() || !sounds_[static_cast<std::size_t>(id)])
        return false;
    const BuildSound *target = sounds_[static_cast<std::size_t>(id)].get();
    for (Voice &voice : voices_)
    {
        if (!voice.stopping && voice.sound.get() == target) BeginStopLocked(voice);
    }
    sounds_[static_cast<std::size_t>(id)].reset();
    return true;
}

std::shared_ptr<const BuildSound> BuildAudio::GetSound(BuildSoundId id) const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    if (id < 0 || static_cast<std::size_t>(id) >= sounds_.size()) return nullptr;
    return sounds_[static_cast<std::size_t>(id)];
}

std::size_t BuildAudio::CountLiveVoicesLocked() const
{
    return static_cast<std::size_t>(std::count_if(voices_.begin(), voices_.end(),
        [](const Voice &voice) { return !voice.stopping; }));
}

/**
 * @brief Finds steal candidate locked using the supplied value.
 * @param priority Priority used when choosing which sound to play.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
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

/**
 * @brief Finds voice locked using the supplied value.
 * @param handle The handle value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
BuildAudio::Voice *BuildAudio::FindVoiceLocked(BuildVoiceHandle handle)
{
    for (Voice &voice : voices_)
    {
        if (voice.handle == handle && !voice.stopping) return &voice;
    }
    return nullptr;
}

/**
 * @brief Finds voice locked using the supplied value.
 * @param handle The handle value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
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
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param userData The user data value used by this operation.
     * @return The push_back value.
     */
    finished_.push_back(voice.userData);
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
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @return The push_back value.
     */
    voices_.push_back(std::move(voice));
    return handle;
}

BuildVoiceHandle BuildAudio::Play(BuildSoundId id, const BuildVoiceParams &params)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return PlayLocked(id, params);
}

bool BuildAudio::Stop(BuildVoiceHandle handle)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    BeginStopLocked(*voice);
    return true;
}

void BuildAudio::StopAll()
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    for (Voice &voice : voices_) BeginStopLocked(voice);
}

bool BuildAudio::IsActive(BuildVoiceHandle handle) const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return FindVoiceLocked(handle) != nullptr;
}

std::uint32_t BuildAudio::GetActiveVoiceCount() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return static_cast<std::uint32_t>(CountLiveVoicesLocked());
}

std::uint32_t BuildAudio::GetMaximumVoices() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return options_.maxVoices;
}

void BuildAudio::SetMaximumVoices(std::uint32_t maximumVoices)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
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
}

bool BuildAudio::IsVoiceAvailable(std::int32_t priority) const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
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
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->volume = ClampI(volume, 0, 255);
    voice->left = ClampI(left, 0, 255);
    voice->right = ClampI(right, 0, 255);
    /**
     * @brief Handles refresh gains locked for this part of NeoBuild.
     * @return The refresh gains locked value.
     */
    RefreshGainsLocked();
    return true;
}

bool BuildAudio::SetPitch(BuildVoiceHandle handle, std::int32_t cents)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->pitchRatio = PitchCentsToRatio(cents);
    return true;
}

bool BuildAudio::SetFrequency(BuildVoiceHandle handle, std::uint32_t hertz)
{
    if (hertz == 0) return false;
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    Voice *voice = FindVoiceLocked(handle);
    if (!voice) return false;
    voice->pitchRatio = std::clamp(static_cast<double>(hertz) / static_cast<double>(voice->sound->sampleRate),
                                   MinimumPitchRatio, MaximumPitchRatio);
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
    /**
     * @brief Handles compute pan3 d for this part of NeoBuild.
     * @param angle The angle value used by this operation.
     * @param distance The distance value used by this operation.
     * @param volume Playback volume.
     * @param left The left value used by this operation.
     * @param right The right value used by this operation.
     * @return The compute pan3 d value.
     */
    ComputePan3D(angle, distance, volume, left, right);
    return SetPan(handle, volume, left, right);
}

void BuildAudio::SetMasterVolume(std::int32_t volume)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    masterVolume_ = ClampI(volume, 0, 255);
    /**
     * @brief Handles refresh gains locked for this part of NeoBuild.
     * @return The refresh gains locked value.
     */
    RefreshGainsLocked();
}

std::int32_t BuildAudio::GetMasterVolume() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return masterVolume_;
}

void BuildAudio::SetReverseStereo(bool reverse)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    reverseStereo_ = reverse;
    /**
     * @brief Handles refresh gains locked for this part of NeoBuild.
     * @return The refresh gains locked value.
     */
    RefreshGainsLocked();
}

bool BuildAudio::GetReverseStereo() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return reverseStereo_;
}

void BuildAudio::SetReverb(std::int32_t amount)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    reverbAmount_ = ClampI(amount, 0, 255);
}

std::int32_t BuildAudio::GetReverb() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return reverbAmount_;
}

void BuildAudio::SetReverbDelay(std::int32_t milliseconds)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    reverbDelayMs_ = ClampI(milliseconds, 0, static_cast<std::int32_t>(MaximumReverbDelayMs));
}

std::int32_t BuildAudio::GetReverbDelay() const
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    return reverbDelayMs_;
}

void BuildAudio::SetVoiceFinishedCallback(VoiceFinishedCallback callback)
{
    /**
     * @brief Handles lock for this part of NeoBuild.
     * @param mutex_ The mutex_ value used by this operation.
     * @return The lock value.
     */
    std::lock_guard<std::mutex> lock(mutex_);
    finishedCallback_ = std::move(callback);
}

void BuildAudio::Update()
{
    std::vector<std::uint64_t> pending;
    VoiceFinishedCallback callback;
    {
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        /**
         * @brief Handles swap for this part of NeoBuild.
         * @param finished_ The finished_ value used by this operation.
         * @return The swap value.
         */
        pending.swap(finished_);
        callback = finishedCallback_;
    }
    // Callbacks run outside the lock so they may call back into the mixer.
    if (!callback) return;
    for (const std::uint64_t userData : pending) callback(userData);
}

void BuildAudio::RenderVoicesLocked(float *mix, std::uint32_t frames)
{
    constexpr float Normalize = 1.0f / 32768.0f;
    const double outputRate = static_cast<double>(mixRate_);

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

        for (std::uint32_t i = 0; i < frames; ++i)
        {
            std::size_t index = static_cast<std::size_t>(position);
            if (!voice.loop && index >= frameCount)
            {
                ended = true;
                break;
            }
            const float fraction = static_cast<float>(position - static_cast<double>(index));

            std::size_t next = index + 1;
            if (voice.loop)
            {
                if (next >= voice.loopEnd) next = voice.loopStart;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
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
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @param userData The user data value used by this operation.
             * @return The push_back value.
             */
            finished_.push_back(voice.userData);
        }
    }

    // Stopping voices have faded for one full block and can be released.
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @return The erase value.
     */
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
        /**
         * @brief Handles lock for this part of NeoBuild.
         * @param mutex_ The mutex_ value used by this operation.
         * @return The lock value.
         */
        std::lock_guard<std::mutex> lock(mutex_);
        if (initialized_)
        {
            /**
             * @brief Handles render voices locked for this part of NeoBuild.
             * @param interleavedStereo The interleaved stereo value used by this operation.
             * @param frames The frames value used by this operation.
             * @return The render voices locked value.
             */
            RenderVoicesLocked(interleavedStereo, frames);
            /**
             * @brief Applies reverb locked to the current object or world.
             * @param interleavedStereo The interleaved stereo value used by this operation.
             * @param frames The frames value used by this operation.
             * @return The apply reverb locked value.
             */
            ApplyReverbLocked(interleavedStereo, frames);
        }
    }
    /**
     * @brief Handles render for this part of NeoBuild.
     * @param interleavedStereo The interleaved stereo value used by this operation.
     * @param frames The frames value used by this operation.
     * @return The render value.
     */
    music_.Render(interleavedStereo, frames);

    const std::size_t count = static_cast<std::size_t>(frames) * 2;
    for (std::size_t i = 0; i < count; ++i)
        interleavedStereo[i] = std::clamp(interleavedStereo[i], -1.0f, 1.0f);
}
