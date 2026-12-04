/**
 * @file BuildCache.h
 * @brief Stores reusable engine data so it does not need to be rebuilt every frame.
 */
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

/**
 * @brief Stores reusable engine data so it does not need to be rebuilt every frame.
 */
class BUILD_ENGINE_API BuildCache : public BuildModule
{
public:
    /**
     * @brief Creates this object and sets up its initial state.
     * @param capacityBytes The capacity bytes value used by this operation.
     */
    explicit BuildCache(std::size_t capacityBytes = 64 * 1024 * 1024);
    /**
     * @brief Handles find for this object.
     * @param key Key whose state should be checked.
     * @return The find value.
     */
    std::shared_ptr<const std::vector<std::uint8_t>> Find(const std::string &key);
    /**
     * @brief Handles insert for this object.
     * @param key Key whose state should be checked.
     * @param data Data buffer used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Insert(std::string key, std::vector<std::uint8_t> data);
    /**
     * @brief Handles erase for this object.
     * @param key Key whose state should be checked.
     */
    void Erase(const std::string &key);
    /**
     * @brief Handles clear for this object.
     */
    void Clear() noexcept;
    /**
     * @brief Returns the current used bytes.
     * @return The used bytes value.
     */
    std::size_t GetUsedBytes() const noexcept;
    /**
     * @brief Returns the current capacity bytes.
     * @return The capacity bytes value.
     */
    std::size_t GetCapacityBytes() const noexcept;

private:
    /**
     * @brief Stores the entry data used by this part of NeoBuild.
     */
    struct Entry
    {
        std::shared_ptr<std::vector<std::uint8_t>> data;
        std::list<std::string>::iterator lruPosition;
    };

    /**
     * @brief Handles touch for this object.
     * @param entry The entry value used by this operation.
     */
    void Touch(typename std::unordered_map<std::string, Entry>::iterator entry);
    /**
     * @brief Handles evict for this object.
     */
    void Evict();

    std::size_t capacityBytes_;
    std::size_t usedBytes_ = 0;
    std::list<std::string> lru_;
    std::unordered_map<std::string, Entry> entries_;
};
