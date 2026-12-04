/**
 * @file BuildAnmPlayer.cpp
 * @brief Plays ANM animations by decoding frames, advancing palette cycles and drawing the current frame.
 */
#include "BuildAnmPlayer.h"

#include "../Core/BuildWorld.h"
#include "../Resources/BuildFileSystem.h"
#include "../View/BuildViewSystem.h"

#include <algorithm>
#include <cmath>
#include <utility>

bool BuildAnmPlayer::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    if (!imports.fileSystem || !imports.view || !imports.world)
    {
        BuildModule::Shutdown();
        return false;
    }
    return true;
}

void BuildAnmPlayer::Shutdown() noexcept
{

    Stop();
    BuildModule::Shutdown();
}

bool BuildAnmPlayer::PlayResource(const std::string &resourceName, std::string *error)
{

    Stop();
    if (!IsInitialized() || !imports_ || !imports_->fileSystem ||
        !imports_->view || !imports_->world)
    {
        const std::string message = "ANM playback service is not initialized";

        Fail(message);
        if (error) *error = message;
        return false;
    }
    if (resourceName.empty() || resourceName.size() > 1024u)
    {
        const std::string message = "ANM resource name is empty or too long";

        Fail(message);
        if (error) *error = message;
        return false;
    }

    std::vector<std::uint8_t> data;
    if (!imports_->fileSystem->ReadFile(resourceName, data) &&

        !imports_->fileSystem->ReadGroupEntry(resourceName, data))
    {
        const std::string message = "ANM resource could not be found: " + resourceName;

        Fail(message);
        if (error) *error = message;
        return false;
    }

    BuildAnmAnimation loadedAnimation;
    std::string decodeError;
    if (!loadedAnimation.Load(data, &decodeError))
    {
        const std::string message = "ANM resource could not be decoded: " + decodeError;

        Fail(message);
        if (error) *error = message;
        return false;
    }
    if (loadedAnimation.GetPlaybackFrameCount() == 0 ||

        !loadedAnimation.DecodeFrame(0, framePixels_, &decodeError))
    {
        const std::string message = decodeError.empty()
            ? "ANM resource contains no playable frames"
            : "ANM first frame could not be decoded: " + decodeError;

        Fail(message);
        if (error) *error = message;
        return false;
    }

    animation_ = std::move(loadedAnimation);
    resourceName_ = resourceName;
    elapsedSeconds_ = 0.0;
    currentFrame_ = 0;

    error_.clear();
    state_ = State::Playing;
    if (error) error->clear();
    return true;
}

void BuildAnmPlayer::Update(double deltaSeconds)
{
    if (state_ != State::Playing || !std::isfinite(deltaSeconds) || deltaSeconds <= 0.0)
        return;

    const std::size_t frameCount = animation_.GetPlaybackFrameCount();
    const std::uint16_t frameRate = std::max<std::uint16_t>(

        animation_.GetFramesPerSecond(), 1u);
    if (frameCount == 0)
    {
        state_ = State::Finished;

        framePixels_.clear();
        return;
    }

    elapsedSeconds_ += std::min(deltaSeconds, 0.25);
    const double duration = static_cast<double>(frameCount) /
        static_cast<double>(frameRate);
    if (elapsedSeconds_ >= duration)
    {
        state_ = State::Finished;

        framePixels_.clear();
        return;
    }

    const std::size_t targetFrame = std::min(
        static_cast<std::size_t>(elapsedSeconds_ * frameRate),
        frameCount - 1u);
    if (targetFrame == currentFrame_) return;

    std::string decodeError;
    if (!animation_.DecodeFrame(targetFrame, framePixels_, &decodeError))
    {

        Fail("ANM frame " + std::to_string(targetFrame) +
             " could not be decoded: " + decodeError);
        return;
    }
    currentFrame_ = targetFrame;
}

bool BuildAnmPlayer::Render()
{
    if (state_ != State::Playing || framePixels_.empty() ||
        !imports_ || !imports_->view || !imports_->world)
        return false;

    const BuildViewport &viewport = imports_->world->viewport;
    if (viewport.width == 0 || viewport.height == 0)
    {

        Fail("ANM playback has no active viewport");
        return false;
    }

    const float scale = std::min(
        static_cast<float>(viewport.width) / BuildAnmAnimation::Width,
        static_cast<float>(viewport.height) / BuildAnmAnimation::Height);
    const float drawWidth = BuildAnmAnimation::Width * scale;
    const float drawHeight = BuildAnmAnimation::Height * scale;
    const float centerX = static_cast<float>(viewport.width) * 0.5f;
    const float centerY = static_cast<float>(viewport.height) * 0.5f;
    const std::uint8_t backgroundPixel = 0;
    if (!imports_->view->DrawIndexedImage(
            &backgroundPixel, 1u, 1u, 1u,

            animation_.GetPalette().data(),
            centerX, centerY,
            static_cast<float>(viewport.width),
            static_cast<float>(viewport.height)))
    {

        Fail("The active view could not clear the ANM background");
        return false;
    }
    if (!imports_->view->DrawIndexedImage(

            framePixels_.data(), framePixels_.size(),
            BuildAnmAnimation::Width, BuildAnmAnimation::Height,

            animation_.GetPalette().data(),
            centerX, centerY, drawWidth, drawHeight))
    {

        Fail("The active view could not display the indexed ANM frame");
        return false;
    }
    return true;
}

void BuildAnmPlayer::Skip() noexcept
{
    if (state_ != State::Playing) return;
    state_ = State::Skipped;

    framePixels_.clear();
    elapsedSeconds_ = 0.0;
}

void BuildAnmPlayer::Stop() noexcept
{

    animation_.Clear();

    framePixels_.clear();

    resourceName_.clear();

    error_.clear();
    elapsedSeconds_ = 0.0;
    currentFrame_ = 0;
    state_ = State::Stopped;
}

BuildAnmPlayer::State BuildAnmPlayer::GetState() const noexcept
{
    return state_;
}

bool BuildAnmPlayer::IsPlaying() const noexcept
{
    return state_ == State::Playing;
}

std::size_t BuildAnmPlayer::GetCurrentFrame() const noexcept
{
    return currentFrame_;
}

std::size_t BuildAnmPlayer::GetPlaybackFrameCount() const noexcept
{
    return animation_.GetPlaybackFrameCount();
}

std::size_t BuildAnmPlayer::GetRecordCount() const noexcept
{
    return animation_.GetFrameCount();
}

std::uint16_t BuildAnmPlayer::GetFramesPerSecond() const noexcept
{
    return animation_.GetFramesPerSecond();
}

const std::array<std::uint8_t, 768> &BuildAnmPlayer::GetPalette() const noexcept
{
    return animation_.GetPalette();
}

const std::string &BuildAnmPlayer::GetError() const noexcept
{
    return error_;
}

void BuildAnmPlayer::Fail(const std::string &message)
{

    animation_.Clear();

    framePixels_.clear();

    resourceName_.clear();
    elapsedSeconds_ = 0.0;
    currentFrame_ = 0;
    error_ = message;
    state_ = State::Failed;
}
