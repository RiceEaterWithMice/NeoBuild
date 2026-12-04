/**
 * @file BuildCache.cpp
 * @brief Stores decoded resource data and evicts older entries when the cache reaches its memory limit.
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

    Touch(entry);
    return entry->second.data;
}

bool BuildCache::Insert(std::string key, std::vector<std::uint8_t> data)
{
    if (data.size() > capacityBytes_) return false;

    Erase(key);


    lru_.push_front(key);
    auto block = std::make_shared<std::vector<std::uint8_t>>(std::move(data));
    usedBytes_ += block->size();

    entries_.emplace(std::move(key), Entry{ std::move(block), lru_.begin() });

    Evict();
    return true;
}

void BuildCache::Erase(const std::string &key)
{
    auto entry = entries_.find(key);
    if (entry == entries_.end()) return;
    usedBytes_ -= entry->second.data->size();

    lru_.erase(entry->second.lruPosition);

    entries_.erase(entry);
}

void BuildCache::Clear() noexcept
{

    entries_.clear();

    lru_.clear();
    usedBytes_ = 0;
}

std::size_t BuildCache::GetUsedBytes() const noexcept { return usedBytes_; }
std::size_t BuildCache::GetCapacityBytes() const noexcept { return capacityBytes_; }

void BuildCache::Touch(typename std::unordered_map<std::string, Entry>::iterator entry)
{

    lru_.splice(lru_.begin(), lru_, entry->second.lruPosition);
    entry->second.lruPosition = lru_.begin();
}

void BuildCache::Evict()
{
    while (usedBytes_ > capacityBytes_ && !lru_.empty())

        Erase(lru_.back());
}
