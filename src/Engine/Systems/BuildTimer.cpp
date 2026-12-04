/**
 * @file BuildTimer.cpp
 * @brief Measures frame time, accumulates fixed simulation steps and runs scheduled callbacks.
 */
#include "BuildTimer.h"

#include <algorithm>
#include <utility>

bool BuildTimer::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;

    Reset();
    return true;
}

void BuildTimer::Reset() noexcept
{

    CancelAll();
    start_ = Clock::now();
    previous_ = start_;
    nextTimerId_ = 1;
}

std::uint64_t BuildTimer::GetElapsedMilliseconds() const noexcept
{
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start_).count());
}

double BuildTimer::GetDeltaSeconds() noexcept
{
    const auto now = Clock::now();
    const double delta = std::chrono::duration<double>(now - previous_).count();
    previous_ = now;
    return delta;
}

std::uint64_t BuildTimer::GetTicksPerSecond() const noexcept
{
    return static_cast<std::uint64_t>(Clock::period::den / Clock::period::num);
}

BuildTimer::TimerId BuildTimer::ScheduleAfter(std::chrono::milliseconds delay,
                                               Callback callback,
                                               std::chrono::milliseconds repeat)
{
    if (!callback) return 0;
    return ScheduleAt(Clock::now() + std::max(delay, std::chrono::milliseconds::zero()),
                      std::move(callback), repeat);
}

BuildTimer::TimerId BuildTimer::ScheduleAt(Clock::time_point due, Callback callback,
                                            std::chrono::milliseconds repeat)
{
    if (!callback) return 0;
    TimerId id = nextTimerId_++;
    if (id == 0) id = nextTimerId_++;
    Event event;
    event.id = id;
    event.due = due;
    event.repeat = std::max(repeat, std::chrono::milliseconds::zero());
    event.callback = std::move(callback);
    auto inserted = events_.emplace(EventKey{ event.due, event.id }, std::move(event));

    eventLookup_.emplace(id, inserted.first);
    return id;
}

bool BuildTimer::Cancel(TimerId id) noexcept
{
    const auto found = eventLookup_.find(id);
    if (found == eventLookup_.end()) return false;

    events_.erase(found->second);

    eventLookup_.erase(found);
    return true;
}

void BuildTimer::CancelAll() noexcept
{

    events_.clear();

    eventLookup_.clear();
}

std::size_t BuildTimer::Pump(std::size_t maximumCallbacks)
{
    std::size_t executed = 0;
    while (executed < maximumCallbacks && !events_.empty())
    {
        auto current = events_.begin();
        const auto now = Clock::now();
        if (current->first.first > now) break;

        Event event = std::move(current->second);

        eventLookup_.erase(event.id);

        events_.erase(current);

        if (event.repeat > std::chrono::milliseconds::zero())
        {
            event.due += event.repeat;
            if (event.due <= now) event.due = now + event.repeat;
            auto inserted = events_.emplace(EventKey{ event.due, event.id }, event);
            eventLookup_[event.id] = inserted.first;
        }


        event.callback(event.id);
        ++executed;
    }
    return executed;
}

std::size_t BuildTimer::GetScheduledCount() const noexcept
{
    return events_.size();
}
