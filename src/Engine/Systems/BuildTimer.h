#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <unordered_map>

class BUILD_ENGINE_API BuildTimer : public BuildModule
{
public:
    using Clock = std::chrono::steady_clock;
    using TimerId = std::uint64_t;
    using Callback = std::function<void(TimerId)>;

    bool Initialize(const BuildEngineImports &imports) override;
    void Reset() noexcept;
    std::uint64_t GetElapsedMilliseconds() const noexcept;
    double GetDeltaSeconds() noexcept;
    std::uint64_t GetTicksPerSecond() const noexcept;

    TimerId ScheduleAfter(std::chrono::milliseconds delay, Callback callback,
                          std::chrono::milliseconds repeat = {});
    TimerId ScheduleAt(Clock::time_point due, Callback callback,
                       std::chrono::milliseconds repeat = {});
    bool Cancel(TimerId id) noexcept;
    void CancelAll() noexcept;
    std::size_t Pump(std::size_t maximumCallbacks = 1024);
    std::size_t GetScheduledCount() const noexcept;

private:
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
