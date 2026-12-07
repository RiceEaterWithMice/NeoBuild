#pragma once

#include <filesystem>
#include <string>
#include <string_view>

// Build a filesystem path from UTF-8 text without the deprecated u8path helper.
inline std::filesystem::path BuildPathFromUtf8(std::string_view utf8Path)
{
    if (utf8Path.empty()) return {};

    std::u8string pathText;
    pathText.reserve(utf8Path.size());
    for (const char value : utf8Path)
        pathText.push_back(static_cast<char8_t>(static_cast<unsigned char>(value)));
    return std::filesystem::path(pathText);
}

// Convert a native filesystem path to UTF-8 for APIs that accept std::string.
inline std::string BuildPathToUtf8(const std::filesystem::path &path)
{
    const std::u8string pathText = path.u8string();
    std::string utf8Path;
    utf8Path.reserve(pathText.size());
    for (const char8_t value : pathText)
        utf8Path.push_back(static_cast<char>(value));
    return utf8Path;
}
