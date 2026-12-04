/**
 * @file BuildTimer.h
 * @brief Tracks frame time and the fixed simulation steps used by the engine.
 */
#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>

/**
 * @brief Tracks frame time and the fixed simulation steps used by the engine.
 */
class BUILD_ENGINE_API BuildTimer : public BuildModule
{
public:
    using Clock = std::chrono::steady_clock;
    using TimerId = std::uint64_t;
    using Callback = std::function<void(TimerId)>;

    /**
     * @brief Sets up this object and connects it to the services it needs.
     * @param imports Engine services supplied when the game module starts.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Initialize(const BuildEngineImports &imports) override;
    /**
     * @brief Restores this object to its starting state.
     */
    void Reset() noexcept;
    /**
     * @brief Returns the current elapsed milliseconds.
     * @return The elapsed milliseconds value.
     */
    std::uint64_t GetElapsedMilliseconds() const noexcept;
    /**
     * @brief Returns the current delta seconds.
     * @return The delta seconds value.
     */
    double GetDeltaSeconds() noexcept;
    /**
     * @brief Returns the current ticks per second.
     * @return The ticks per second value.
     */
    std::uint64_t GetTicksPerSecond() const noexcept;

    /**
     * @brief Handles schedule after for this object.
     * @param delay The delay value used by this operation.
     * @param callback The callback value used by this operation.
     * @param repeat The repeat value used by this operation.
     * @return The schedule after value.
     */
    TimerId ScheduleAfter(std::chrono::milliseconds delay, Callback callback,
                          std::chrono::milliseconds repeat = {});
    /**
     * @brief Handles schedule at for this object.
     * @param due The due value used by this operation.
     * @param callback The callback value used by this operation.
     * @param repeat The repeat value used by this operation.
     * @return The schedule at value.
     */
    TimerId ScheduleAt(Clock::time_point due, Callback callback,
                       std::chrono::milliseconds repeat = {});
    /**
     * @brief Handles cancel for this object.
     * @param id The id value used by this operation.
     * @return true when the condition is met; otherwise false.
     */
    bool Cancel(TimerId id) noexcept;
    /**
     * @brief Handles cancel all for this object.
     */
    void CancelAll() noexcept;
    /**
     * @brief Handles pump for this object.
     * @param maximumCallbacks The maximum callbacks value used by this operation.
     * @return The pump value.
     */
    std::size_t Pump(std::size_t maximumCallbacks = 1024);
    /**
     * @brief Returns the current scheduled count.
     * @return The scheduled count value.
     */
    std::size_t GetScheduledCount() const noexcept;

private:
    /**
     * @brief Stores the event data used by this part of NeoBuild.
     */
    struct Event
    {
        TimerId id = 0;
        Clock::time_point due{};
        std::chrono::milliseconds repeat{};
        Callback callback;
    };

    using EventKey = std::pair<Clock::time_point, TimerId>;
    using EventMap = std::map<EventKey, Event>;

    Clock::time_point start_{};
    Clock::time_point previous_{};
    TimerId nextTimerId_ = 1;
    EventMap events_;
    std::unordered_map<TimerId, EventMap::iterator> eventLookup_;
};
