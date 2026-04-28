#pragma once

#include "../Core/BuildExport.h"

#include "../Core/BuildModule.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

class BUILD_ENGINE_API BuildCache : public BuildModule
{
public:
    explicit BuildCache(std::size_t capacityBytes = 64 * 1024 * 1024);
    std::shared_ptr<const std::vector<std::uint8_t>> Find(const std::string &key);
    bool Insert(std::string key, std::vector<std::uint8_t> data);
    void Erase(const std::string &key);
    void Clear() noexcept;
    std::size_t GetUsedBytes() const noexcept;
    std::size_t GetCapacityBytes() const noexcept;

private:
    struct Entry
    {
        std::shared_ptr<std::vector<std::uint8_t>> data;
        std::list<std::string>::iterator lruPosition;
    };

    void Touch(typename std::unordered_map<std::string, Entry>::iterator entry);
    void Evict();

    std::size_t capacityBytes_;
    std::size_t usedBytes_ = 0;
    std::list<std::string> lru_;
    std::unordered_map<std::string, Entry> entries_;
};
