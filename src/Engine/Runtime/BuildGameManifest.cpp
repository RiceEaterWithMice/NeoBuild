/**
 * @file BuildGameManifest.cpp
 * @brief Reads the manifest that tells the host which game module and data folder to load.
 */
#include "BuildGameManifest.h"

#include <charconv>
#include <fstream>
#include <iterator>
#include <limits>
#include <string_view>

/**
 * @brief Handles skip json whitespace for this part of NeoBuild.
 * @param source Source data used by this operation.
 * @param position Position in world coordinates.
 */
static void SkipJsonWhitespace(std::string_view source, std::size_t &position)
{
    while (position < source.size())
    {
        const char value = source[position];
        if (value != ' ' && value != '\t' && value != '\r' && value != '\n') break;
        ++position;
    }
}

/**
 * @brief Handles parse json string for this part of NeoBuild.
 * @param source Source data used by this operation.
 * @param position Position in world coordinates.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ParseJsonString(std::string_view source, std::size_t &position, std::string &value)
{
    /**
     * @brief Handles skip json whitespace for this part of NeoBuild.
     * @param source Source data used by this operation.
     * @param position Position in world coordinates.
     * @return The skip json whitespace value.
     */
    SkipJsonWhitespace(source, position);
    if (position >= source.size() || source[position] != '"') return false;
    ++position;
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    value.clear();

    while (position < source.size())
    {
        const unsigned char current = static_cast<unsigned char>(source[position++]);
        if (current == '"') return true;
        if (current < 0x20u) return false;
        if (current != '\\')
        {
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            value.push_back(static_cast<char>(current));
            continue;
        }
        if (position >= source.size()) return false;
        const char escaped = source[position++];
        switch (escaped)
        {
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case '"': value.push_back('"'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case '\\': value.push_back('\\'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case '/': value.push_back('/'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case 'b': value.push_back('\b'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case 'f': value.push_back('\f'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case 'n': value.push_back('\n'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case 'r': value.push_back('\r'); break;
        /**
         * @brief Handles push_back for this part of NeoBuild.
         * @return The push_back value.
         */
        case 't': value.push_back('\t'); break;
        case 'u':
        {
            if (position + 4 > source.size()) return false;
            unsigned int codepoint = 0;
            for (unsigned int digit = 0; digit < 4; ++digit)
            {
                const char hex = source[position++];
                codepoint <<= 4u;
                if (hex >= '0' && hex <= '9') codepoint |= static_cast<unsigned int>(hex - '0');
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
                else if (hex >= 'a' && hex <= 'f') codepoint |= static_cast<unsigned int>(hex - 'a' + 10);
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
                else if (hex >= 'A' && hex <= 'F') codepoint |= static_cast<unsigned int>(hex - 'A' + 10);
                else return false;
            }
            if (codepoint <= 0x7fu)
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(codepoint));
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            else if (codepoint <= 0x7ffu)
            {
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(0xc0u | (codepoint >> 6u)));
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
            } else
            {
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(0xe0u | (codepoint >> 12u)));
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(0x80u | ((codepoint >> 6u) & 0x3fu)));
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @return The push_back value.
                 */
                value.push_back(static_cast<char>(0x80u | (codepoint & 0x3fu)));
            }
            break;
        }
        default:
            return false;
        }
    }
    return false;
}

/**
 * @brief Finds json string using the supplied value.
 * @param source Source data used by this operation.
 * @param key Key whose state should be checked.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool FindJsonString(std::string_view source, std::string_view key, std::string &value)
{
    std::size_t position = 0;
    while (position < source.size())
    {
        /**
         * @brief Handles skip json whitespace for this part of NeoBuild.
         * @param source Source data used by this operation.
         * @param position Position in world coordinates.
         * @return The skip json whitespace value.
         */
        SkipJsonWhitespace(source, position);
        if (position >= source.size()) break;
        if (source[position] != '"')
        {
            ++position;
            continue;
        }

        std::string property;
        if (!ParseJsonString(source, position, property)) return false;
        /**
         * @brief Handles skip json whitespace for this part of NeoBuild.
         * @param source Source data used by this operation.
         * @param position Position in world coordinates.
         * @return The skip json whitespace value.
         */
        SkipJsonWhitespace(source, position);
        if (position >= source.size() || source[position] != ':') continue;
        ++position;
        if (property == key) return ParseJsonString(source, position, value);
    }
    return false;
}

/**
 * @brief Finds json unsigned using the supplied value.
 * @param source Source data used by this operation.
 * @param key Key whose state should be checked.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool FindJsonUnsigned(std::string_view source, std::string_view key, std::uint32_t &value)
{
    std::size_t position = 0;
    while (position < source.size())
    {
        /**
         * @brief Handles skip json whitespace for this part of NeoBuild.
         * @param source Source data used by this operation.
         * @param position Position in world coordinates.
         * @return The skip json whitespace value.
         */
        SkipJsonWhitespace(source, position);
        if (position >= source.size()) break;
        if (source[position] != '"')
        {
            ++position;
            continue;
        }

        std::string property;
        if (!ParseJsonString(source, position, property)) return false;
        /**
         * @brief Handles skip json whitespace for this part of NeoBuild.
         * @param source Source data used by this operation.
         * @param position Position in world coordinates.
         * @return The skip json whitespace value.
         */
        SkipJsonWhitespace(source, position);
        if (position >= source.size() || source[position] != ':') continue;
        ++position;
        /**
         * @brief Handles skip json whitespace for this part of NeoBuild.
         * @param source Source data used by this operation.
         * @param position Position in world coordinates.
         * @return The skip json whitespace value.
         */
        SkipJsonWhitespace(source, position);
        if (property != key) continue;

        const char *begin = source.data() + position;
        const char *end = source.data() + source.size();
        const auto parsed = std::from_chars(begin, end, value);
        if (parsed.ec != std::errc{} || value == 0) return false;
        const char *cursor = parsed.ptr;
        while (cursor < end && (*cursor == ' ' || *cursor == '\t' || *cursor == '\r' || *cursor == '\n'))
            ++cursor;
        return cursor == end || *cursor == ',' || *cursor == '}';
    }
    return false;
}

bool BuildGameManifest::Load(const std::filesystem::path &path,
                             BuildGameManifestData &manifest,
                             std::string *error) const
{
    /**
     * @brief Handles file for this part of NeoBuild.
     * @param path File path used by this operation.
     * @param binary The binary value used by this operation.
     * @return The file value.
     */
    std::ifstream file(path, std::ios::binary);
    if (!file)
    {
        if (error) *error = "Unable to open game manifest: " + path.string();
        return false;
    }

    /**
     * @brief Handles source for this part of NeoBuild.
     * @return The source value.
     */
    const std::string source((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    if (source.empty() || source.size() > 1024u * 1024u)
    {
        if (error) *error = "Game manifest is empty or exceeds 1 MiB";
        return false;
    }

    BuildGameManifestData result;
    std::string apiVersionText;
    if (!FindJsonString(source, "id", result.id) || result.id.empty() ||
        /**
         * @brief Finds json string using the supplied value.
         * @param source Source data used by this operation.
         * @param name Name of the item to find.
         * @return The find json string value.
         */
        !FindJsonString(source, "name", result.name) || result.name.empty() ||
        /**
         * @brief Finds json string using the supplied value.
         * @param source Source data used by this operation.
         * @param apiVersionText The api version text value used by this operation.
         * @return The find json string value.
         */
        !FindJsonString(source, "module", apiVersionText) || apiVersionText.empty())
    {
        if (error) *error = "Game manifest must define non-empty id, name and module strings";
        return false;
    }
    result.module = std::filesystem::u8path(apiVersionText);
    if (result.module.is_absolute())
    {
        if (error) *error = "Game manifest module path must be relative to the manifest directory";
        return false;
    }

    std::string version;
    if (FindJsonString(source, "version", version)) result.version = version;
    std::string contentDirectory;
    if (FindJsonString(source, "contentDirectory", contentDirectory))
        result.contentDirectory = std::filesystem::u8path(contentDirectory);
    else
        result.contentDirectory = "Data";

    std::uint32_t apiVersion = 0;
    if (!FindJsonUnsigned(source, "apiVersion", apiVersion))
    {
        if (error) *error = "Game manifest must define a positive integer apiVersion";
        return false;
    }
    result.apiVersion = apiVersion;
    if (!result.contentDirectory.empty() && result.contentDirectory.is_absolute())
    {
        if (error) *error = "Game manifest contentDirectory must be relative to the manifest directory";
        return false;
    }
    result.manifestPath = std::filesystem::absolute(path);
    manifest = std::move(result);
    return true;
}
