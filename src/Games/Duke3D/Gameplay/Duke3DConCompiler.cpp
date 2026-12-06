#include "Duke3DConCompiler.h"

#include <Resources/BuildFileSystem.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace
{
constexpr std::size_t MaximumSourceFileSize = 4u * 1024u * 1024u;
constexpr std::size_t MaximumTotalSourceSize = 16u * 1024u * 1024u;
constexpr std::size_t MaximumSourceFiles = 64;
constexpr std::size_t MaximumTokensPerFile = 500000;

struct ConLine
{
    std::size_t number = 0;
    std::vector<std::string> tokens;
};

struct ConSource
{
    std::string path;
    std::string outputPath;
    std::vector<ConLine> lines;
    bool looseFile = false;
};

std::string Lowercase(std::string value)
{
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        });
    return value;
}

std::string NormalizeSeparators(std::string value)
{
    std::replace(value.begin(), value.end(), '\\', '/');
    return value;
}

bool NormalizePath(const std::string &input, std::string &output)
{
    std::string path = NormalizeSeparators(input);
    if (path.empty() || path.front() == '/' ||
        path.find(':') != std::string::npos)
        return false;

    std::vector<std::string> parts;
    std::istringstream stream(path);
    std::string part;
    while (std::getline(stream, part, '/'))
    {
        if (part.empty() || part == ".") continue;
        if (part == "..")
        {
            if (parts.empty()) return false;
            parts.pop_back();
            continue;
        }
        parts.push_back(part);
    }

    if (parts.empty()) return false;
    output.clear();
    for (const std::string &entry : parts)
    {
        if (!output.empty()) output.push_back('/');
        output += entry;
    }
    return true;
}

std::string ParentPath(const std::string &path)
{
    const std::size_t separator = path.find_last_of('/');
    return separator == std::string::npos ? std::string{} : path.substr(0, separator);
}

bool IsConFile(const std::string &path)
{
    const std::size_t extension = path.find_last_of('.');
    return extension != std::string::npos &&
        Lowercase(path.substr(extension)) == ".con";
}

std::string MakeOutputPath(const std::string &sourcePath)
{
    const std::size_t extension = sourcePath.find_last_of('.');
    const std::string stem = extension == std::string::npos
        ? sourcePath : sourcePath.substr(0, extension);
    return "Scripts/CON/" + stem + ".pluto";
}

std::string LuaString(const std::string &value)
{
    std::ostringstream output;
    output << '"';
    for (unsigned char character : value)
    {
        switch (character)
        {
        case '\\': output << "\\\\"; break;
        case '"': output << "\\\""; break;
        case '\n': output << "\\n"; break;
        case '\r': output << "\\r"; break;
        case '\t': output << "\\t"; break;
        default:
            if (character < 32 || character == 127)
            {
                static constexpr char Hex[] = "0123456789ABCDEF";
                output << "\\x" << Hex[character >> 4] << Hex[character & 15];
            } else
            {
                output << static_cast<char>(character);
            }
            break;
        }
    }
    output << '"';
    return output.str();
}

bool Tokenize(const std::string &source, std::vector<ConLine> &lines,
              std::string *error, const std::string &path)
{
    lines.clear();
    ConLine currentLine;
    std::size_t lineNumber = 1;
    std::size_t tokenCount = 0;
    bool inBlockComment = false;

    const auto finishLine = [&]()
    {
        if (!currentLine.tokens.empty())
        {
            lines.push_back(std::move(currentLine));
            currentLine = {};
        }
        currentLine.number = lineNumber;
    };
    currentLine.number = lineNumber;

    for (std::size_t index = 0; index < source.size();)
    {
        const char character = source[index];
        const char next = index + 1 < source.size() ? source[index + 1] : '\0';

        if (inBlockComment)
        {
            if (character == '*' && next == '/')
            {
                inBlockComment = false;
                index += 2;
            } else
            {
                if (character == '\n')
                {
                    ++lineNumber;
                    finishLine();
                }
                ++index;
            }
            continue;
        }

        if (character == '/' && next == '*')
        {
            inBlockComment = true;
            index += 2;
            continue;
        }
        if (character == '/' && next == '/')
        {
            while (index < source.size() && source[index] != '\n') ++index;
            continue;
        }
        if (character == '\n')
        {
            ++lineNumber;
            finishLine();
            ++index;
            continue;
        }
        if (character == '\r' || character == ' ' || character == '\t' ||
            character == '\f' || character == '\v')
        {
            ++index;
            continue;
        }

        std::string token;
        if (character == '"' || character == '\'')
        {
            const char quote = character;
            ++index;
            bool closed = false;
            while (index < source.size())
            {
                const char value = source[index++];
                if (value == quote)
                {
                    closed = true;
                    break;
                }
                if (value == '\\' && index < source.size())
                {
                    const char escaped = source[index++];
                    switch (escaped)
                    {
                    case 'n': token.push_back('\n'); break;
                    case 'r': token.push_back('\r'); break;
                    case 't': token.push_back('\t'); break;
                    default: token.push_back(escaped); break;
                    }
                } else
                {
                    if (value == '\n')
                    {
                        ++lineNumber;
                        finishLine();
                    }
                    token.push_back(value);
                }
            }
            if (!closed)
            {
                if (error) *error = path + ":" + std::to_string(lineNumber) +
                    ": quoted text is missing its closing quote";
                return false;
            }
        } else if (character == '{' || character == '}')
        {
            token.push_back(character);
            ++index;
        } else
        {
            while (index < source.size())
            {
                const char value = source[index];
                if (value == '\n' || value == '\r' || value == ' ' ||
                    value == '\t' || value == '\f' || value == '\v' ||
                    value == '{' || value == '}' ||
                    (value == '/' && index + 1 < source.size() &&
                     (source[index + 1] == '/' || source[index + 1] == '*')))
                    break;
                token.push_back(value);
                ++index;
            }
        }

        if (!token.empty())
        {
            currentLine.tokens.push_back(std::move(token));
            ++tokenCount;
            if (tokenCount > MaximumTokensPerFile)
            {
                if (error) *error = path + ": script contains too many tokens";
                return false;
            }
        }
    }

    if (inBlockComment)
    {
        if (error) *error = path + ":" + std::to_string(lineNumber) +
            ": block comment is missing */";
        return false;
    }

    finishLine();
    return true;
}

bool ReadConFile(const BuildFileSystem &fileSystem, const std::string &path,
                 std::string &contents, bool &looseFile)
{
    std::vector<std::uint8_t> bytes;
    if (fileSystem.ReadFile(path, bytes))
    {
        looseFile = true;
    } else if (fileSystem.ReadGroupEntry(path, bytes))
    {
        looseFile = false;
    } else
    {
        return false;
    }

    if (bytes.size() > MaximumSourceFileSize) return false;
    contents.assign(bytes.begin(), bytes.end());
    return true;
}

std::string GeneratePluto(const ConSource &source)
{
    std::ostringstream output;
    output << "-- Generated from " << source.path << ". Do not edit this file.\n";
    output << "CON = CON or { files = {}, variables = {}, defines = {}, events = {} }\n";
    output << "CON.register_file({\n";
    output << "    name = " << LuaString(source.path) << ",\n";
    output << "    lines = {\n";
    for (const ConLine &line : source.lines)
    {
        output << "        { line = " << line.number << ", tokens = {";
        for (std::size_t index = 0; index < line.tokens.size(); ++index)
        {
            if (index != 0) output << ", ";
            output << LuaString(line.tokens[index]);
        }
        output << "} },\n";
    }
    output << "    }\n";
    output << "})\n";
    return output.str();
}

class Conversion final
{
public:
    explicit Conversion(const BuildFileSystem &fileSystem) : fileSystem_(fileSystem) {}

    bool Run(std::string *error)
    {
        static constexpr const char *RootFiles[] = {
            "GAME.CON", "DEFS.CON", "USER.CON"
        };

        for (const char *root : RootFiles)
        {
            std::string normalized;
            if (!NormalizePath(root, normalized)) continue;
            std::string contents;
            bool looseFile = false;
            if (!ReadConFile(fileSystem_, normalized, contents, looseFile))
                continue;
            if (!Visit(normalized, std::move(contents), looseFile, error))
                return false;
        }

        std::vector<std::string> writtenFiles;
        for (const ConSource &source : sources_)
        {
            const std::string generated = GeneratePluto(source);
            const std::vector<std::uint8_t> bytes(generated.begin(), generated.end());
            if (!fileSystem_.WriteFile(source.outputPath, bytes))
            {
                if (error) *error = "could not write generated Pluto file '" +
                    source.outputPath + "'";
                RemoveGeneratedFiles(writtenFiles);
                return false;
            }
            writtenFiles.push_back(source.outputPath);
        }

        const std::string manifest = GenerateManifest();
        const std::vector<std::uint8_t> manifestBytes(manifest.begin(), manifest.end());
        if (!fileSystem_.WriteFile(Duke3DConCompiler::ManifestPath, manifestBytes))
        {
            if (error) *error = "could not write the generated CON manifest";
            RemoveGeneratedFiles(writtenFiles);
            return false;
        }

        // The manifest is the completion marker. Source files are deleted only
        // after all generated files are safely on disk.
        for (const std::string &path : looseSources_)
            fileSystem_.DeleteFile(path);

        if (error) error->clear();
        return true;
    }

private:
    bool Visit(const std::string &path, std::string contents, bool looseFile,
               std::string *error)
    {
        const std::string key = Lowercase(path);
        if (completed_.find(key) != completed_.end()) return true;
        if (active_.find(key) != active_.end())
        {
            if (error) *error = "CON include cycle detected at '" + path + "'";
            return false;
        }
        if (completed_.size() + active_.size() >= MaximumSourceFiles)
        {
            if (error) *error = "CON include tree contains too many files";
            return false;
        }

        totalSourceSize_ += contents.size();
        if (totalSourceSize_ > MaximumTotalSourceSize)
        {
            if (error) *error = "CON include tree exceeds the 16 MiB limit";
            return false;
        }

        ConSource source;
        source.path = path;
        source.outputPath = MakeOutputPath(path);
        source.looseFile = looseFile;
        if (!Tokenize(contents, source.lines, error, path)) return false;

        active_.insert(key);
        if (looseFile) looseSources_.insert(path);

        for (const ConLine &line : source.lines)
        {
            if (line.tokens.empty() || Lowercase(line.tokens.front()) != "include")
                continue;
            if (line.tokens.size() != 2)
            {
                if (error) *error = path + ":" + std::to_string(line.number) +
                    ": include expects exactly one file name";
                active_.erase(key);
                return false;
            }

            std::string includePath;
            const std::string parent = ParentPath(path);
            const std::string combined = parent.empty()
                ? line.tokens[1] : parent + "/" + line.tokens[1];
            if (!NormalizePath(combined, includePath) || !IsConFile(includePath))
            {
                if (error) *error = path + ":" + std::to_string(line.number) +
                    ": include path is invalid";
                active_.erase(key);
                return false;
            }

            std::string includedContents;
            bool includedLooseFile = false;
            if (!ReadConFile(fileSystem_, includePath, includedContents, includedLooseFile))
            {
                if (error) *error = path + ":" + std::to_string(line.number) +
                    ": included CON file '" + includePath + "' could not be read";
                active_.erase(key);
                return false;
            }
            if (!Visit(includePath, std::move(includedContents), includedLooseFile, error))
            {
                active_.erase(key);
                return false;
            }
        }

        active_.erase(key);
        completed_.insert(key);
        sources_.push_back(std::move(source));
        return true;
    }

    std::string GenerateManifest() const
    {
        std::ostringstream output;
        output << "-- Generated CON import manifest. Do not edit this file.\n";
        output << "CON = CON or { files = {}, variables = {}, defines = {}, events = {} }\n";
        output << "CON.sources = {\n";
        for (const ConSource &source : sources_)
            output << "    " << LuaString(source.outputPath) << ",\n";
        output << "}\n";
        return output.str();
    }

    void RemoveGeneratedFiles(const std::vector<std::string> &paths) const
    {
        for (const std::string &path : paths)
            fileSystem_.DeleteFile(path);
    }

    const BuildFileSystem &fileSystem_;
    std::vector<ConSource> sources_;
    std::set<std::string> active_;
    std::set<std::string> completed_;
    std::set<std::string> looseSources_;
    std::size_t totalSourceSize_ = 0;
};
}

bool Duke3DConCompiler::Convert(const BuildGameImports &imports,
                                std::string *error) const
{
    if (!imports.fileSystem)
    {
        if (error) *error = "game file service is not available";
        return false;
    }

    std::vector<std::uint8_t> existingManifest;
    if (imports.fileSystem->ReadFile(ManifestPath, existingManifest))
    {
        if (error) error->clear();
        return true;
    }

    Conversion conversion(*imports.fileSystem);
    return conversion.Run(error);
}
