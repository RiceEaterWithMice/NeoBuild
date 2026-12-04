/**
 * @file BuildCache.cpp
 * @brief Stores reusable engine data so it does not need to be rebuilt every frame.
 */
#include "BuildCache.h"

#include <utility>

BuildCache::BuildCache(std::size_t capacityBytes) : capacityBytes_(capacityBytes)
{
}

std::shared_ptr<const std::vector<std::uint8_t>> BuildCache::Find(const std::string &key)
{
    auto entry = entries_.find(key);
    if (entry == entries_.end()) return {};
    /**
     * @brief Handles touch for this part of NeoBuild.
     * @param entry The entry value used by this operation.
     * @return The touch value.
     */
    Touch(entry);
    return entry->second.data;
}

bool BuildCache::Insert(std::string key, std::vector<std::uint8_t> data)
{
    if (data.size() > capacityBytes_) return false;
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param key Key whose state should be checked.
     * @return The erase value.
     */
    Erase(key);

    /**
     * @brief Handles push_front for this part of NeoBuild.
     * @param key Key whose state should be checked.
     * @return The push_front value.
     */
    lru_.push_front(key);
    auto block = std::make_shared<std::vector<std::uint8_t>>(std::move(data));
    usedBytes_ += block->size();
    /**
     * @brief Handles emplace for this part of NeoBuild.
     * @return The emplace value.
     */
    entries_.emplace(std::move(key), Entry{ std::move(block), lru_.begin() });
    /**
     * @brief Handles evict for this part of NeoBuild.
     * @return The evict value.
     */
    Evict();
    return true;
}

void BuildCache::Erase(const std::string &key)
{
    auto entry = entries_.find(key);
    if (entry == entries_.end()) return;
    usedBytes_ -= entry->second.data->size();
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param lruPosition The lru position value used by this operation.
     * @return The erase value.
     */
    lru_.erase(entry->second.lruPosition);
    /**
     * @brief Handles erase for this part of NeoBuild.
     * @param entry The entry value used by this operation.
     * @return The erase value.
     */
    entries_.erase(entry);
}

void BuildCache::Clear() noexcept
{
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    entries_.clear();
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    lru_.clear();
    usedBytes_ = 0;
}

std::size_t BuildCache::GetUsedBytes() const noexcept { return usedBytes_; }
std::size_t BuildCache::GetCapacityBytes() const noexcept { return capacityBytes_; }

void BuildCache::Touch(typename std::unordered_map<std::string, Entry>::iterator entry)
{
    /**
     * @brief Handles splice for this part of NeoBuild.
     * @param lru_ The lru_ value used by this operation.
     * @param lruPosition The lru position value used by this operation.
     * @return The splice value.
     */
    lru_.splice(lru_.begin(), lru_, entry->second.lruPosition);
    entry->second.lruPosition = lru_.begin();
}

void BuildCache::Evict()
{
    while (usedBytes_ > capacityBytes_ && !lru_.empty())
        /**
         * @brief Handles erase for this part of NeoBuild.
         * @return The erase value.
         */
        Erase(lru_.back());
}
