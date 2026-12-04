/**
 * @file BuildTimer.cpp
 * @brief Tracks frame time and the fixed simulation steps used by the engine.
 */
#include "BuildTimer.h"

#include <algorithm>
#include <utility>

bool BuildTimer::Initialize(const BuildEngineImports &imports)
{
    if (!BuildModule::Initialize(imports)) return false;
    /**
     * @brief Restores this object to its starting state.
     * @return The reset value.
     */
    Reset();
    return true;
}

void BuildTimer::Reset() noexcept
{
    /**
     * @brief Handles cancel all for this part of NeoBuild.
     * @return The cancel all value.
     */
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
    /**
     * @brief Handles emplace for this part of NeoBuild.
     * @param id The id value used by this operation.
     * @param first The first value used by this operation.
     * @return The emplace value.
     */
    eventLookup_.emplace(id, inserted.first);
    return id;
}

bool BuildTimer::Cancel(TimerId id) noexcept
{
    const auto found = eventLookup_.find(id);
    if (found == eventLookup_.end()) return false;
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param second The second value used by this operation.
     * @return The erase value.
     */
    events_.erase(found->second);
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param found The found value used by this operation.
     * @return The erase value.
     */
    eventLookup_.erase(found);
    return true;
}

void BuildTimer::CancelAll() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    events_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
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
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @param id The id value used by this operation.
         * @return The erase value.
         */
        eventLookup_.erase(event.id);
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @param current The current value used by this operation.
         * @return The erase value.
         */
        events_.erase(current);

        if (event.repeat > std::chrono::milliseconds::zero())
        {
            event.due += event.repeat;
            if (event.due <= now) event.due = now + event.repeat;
            auto inserted = events_.emplace(EventKey{ event.due, event.id }, event);
            eventLookup_[event.id] = inserted.first;
        }

        /**
         * @brief Handles callback for this part of NeoBuild.
         * @param id The id value used by this operation.
         * @return The callback value.
         */
        event.callback(event.id);
        ++executed;
    }
    return executed;
}

std::size_t BuildTimer::GetScheduledCount() const noexcept
{
    return events_.size();
}
