#pragma once

#include "../Core/BuildExport.h"
#include "../Core/BuildModule.h"
#include "../Resources/BuildAnmAnimation.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// Owns the complete load, decode, clock and indexed-image presentation path
// for an ANM cinematic. Games retain control of their own audio cues and flow.
class BUILD_ENGINE_API BuildAnmPlayer final : public BuildModule
{
public:
    enum class State : std::uint8_t
    {
        Stopped,
        Playing,
        Finished,
        Skipped,
        Failed
    };

    bool Initialize(const BuildEngineImports &imports) override;
    void Shutdown() noexcept override;

    bool PlayResource(const std::string &resourceName, std::string *error = nullptr);
    void Update(double deltaSeconds);
    bool Render();
    void Skip() noexcept;
    void Stop() noexcept;

    State GetState() const noexcept;
    bool IsPlaying() const noexcept;
    std::size_t GetCurrentFrame() const noexcept;
    std::size_t GetPlaybackFrameCount() const noexcept;
    std::size_t GetRecordCount() const noexcept;
    std::uint16_t GetFramesPerSecond() const noexcept;
    const std::array<std::uint8_t, 768> &GetPalette() const noexcept;
    const std::string &GetError() const noexcept;

private:
    void Fail(const std::string &message);

    BuildAnmAnimation animation_;
    std::vector<std::uint8_t> framePixels_;
    std::string resourceName_;
    std::string error_;
    double elapsedSeconds_ = 0.0;
    std::size_t currentFrame_ = 0;
    State state_ = State::Stopped;
};
