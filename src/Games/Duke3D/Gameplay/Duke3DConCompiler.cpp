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

class Duke3DConCompilation final
{
public:
    struct Line
    {
        std::size_t number = 0;
        std::vector<std::string> tokens;
    };

    struct Source
    {
        std::string path;
        std::string outputPath;
        std::vector<Line> lines;
    };

    enum class NodeType : std::uint8_t
    {
        Command,
        Conditional,
        Actor,
        State,
        Action,
        Move,
        Ai,
        Include,
        Startup,
        Definition,
        VariableDefinition,
        ArrayDefinition,
        TextDefinition,
        SoundDefinition,
        LevelDefinition,
        MusicDefinition,
        Block
    };

    struct Node
    {
        NodeType type = NodeType::Command;
        std::string command;
        std::size_t line = 0;
        std::vector<std::string> arguments;
        std::vector<Node> children;
        std::vector<Node> alternate;
        std::string actorType = "0";
    };

    explicit Duke3DConCompilation(const BuildFileSystem &fileSystem)
        : fileSystem_(fileSystem)
    {
    }

    bool Run(std::string *error)
    {
        static constexpr const char *RootFiles[] = {
            "GAME.CON", "USER.CON", "DEFS.CON"
        };

        for (const char *root : RootFiles)
        {
            std::string path;
            if (!NormalizePath(root, path)) continue;
            std::string contents;
            bool looseFile = false;
            if (!ReadConFile(path, contents, looseFile)) continue;
            if (!Visit(path, std::move(contents), looseFile, error)) return false;
            rootOutputs_.push_back(MakeOutputPath(path));
        }

        if (sources_.empty())
        {
            if (error) *error = "no original CON files were found";
            return false;
        }

        std::vector<std::string> writtenFiles;
        for (const Source &source : sources_)
        {
            std::vector<Node> nodes;
            if (!Parse(source, nodes, error))
            {
                RemoveGeneratedFiles(writtenFiles);
                return false;
            }

            const std::string generated = GeneratePluto(source, nodes);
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

        // A manifest is written last so a later launch never treats a partial
        // conversion as complete. Only loose files can be removed; GRP entries
        // stay inside the user's original archive.
        for (const std::string &path : looseSources_)
        {
            if (!fileSystem_.DeleteFile(path))
                deletionWarnings_.push_back(path);
        }

        if (error)
        {
            if (deletionWarnings_.empty()) error->clear();
            else
            {
                *error = "CON conversion completed, but one or more loose source files "
                    "could not be deleted";
            }
        }
        return true;
    }

private:
    static std::string Lowercase(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::tolower(character));
            });
        return value;
    }

    static std::string Uppercase(std::string value)
    {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char character)
            {
                return static_cast<char>(std::toupper(character));
            });
        return value;
    }

    static bool IsInteger(const std::string &value)
    {
        if (value.empty()) return false;
        std::size_t index = value.front() == '-' || value.front() == '+' ? 1u : 0u;
        if (index == value.size()) return false;
        for (; index < value.size(); ++index)
            if (!std::isdigit(static_cast<unsigned char>(value[index]))) return false;
        return true;
    }

    static std::string NormalizeSeparators(std::string value)
    {
        std::replace(value.begin(), value.end(), '\\', '/');
        return value;
    }

    static bool NormalizePath(const std::string &input, std::string &output)
    {
        const std::string path = NormalizeSeparators(input);
        if (path.empty() || path.front() == '/' || path.find(':') != std::string::npos)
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

    static std::string ParentPath(const std::string &path)
    {
        const std::size_t separator = path.find_last_of('/');
        return separator == std::string::npos ? std::string{} : path.substr(0, separator);
    }

    static bool IsConFile(const std::string &path)
    {
        const std::size_t extension = path.find_last_of('.');
        return extension != std::string::npos &&
            Lowercase(path.substr(extension)) == ".con";
    }

    static std::string MakeOutputPath(const std::string &sourcePath)
    {
        const std::size_t extension = sourcePath.find_last_of('.');
        const std::string stem = extension == std::string::npos
            ? sourcePath : sourcePath.substr(0, extension);
        return "Scripts/CON/" + stem + ".pluto";
    }

    static std::string LuaString(const std::string &value)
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
                if (character < 32 || character >= 127)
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

    static std::string Join(const std::vector<std::string> &values,
                            std::size_t start = 0)
    {
        std::string result;
        for (std::size_t index = start; index < values.size(); ++index)
        {
            if (!result.empty()) result.push_back(' ');
            result += values[index];
        }
        return result;
    }

    static std::string ValueExpression(const std::string &value)
    {
        return "CON.value(" + LuaString(value) + ")";
    }

    static std::string ContextValueExpression(const std::string &value,
                                             const std::string &context)
    {
        return "CON.value(" + LuaString(value) + ", " + context + ")";
    }

    static std::string ContextValueList(const std::vector<std::string> &values,
                                        const std::string &context)
    {
        std::ostringstream output;
        output << "{ ";
        for (std::size_t index = 0; index < values.size(); ++index)
        {
            if (index != 0) output << ", ";
            output << ContextValueExpression(values[index], context);
        }
        output << " }";
        return output.str();
    }

    static std::string ValueList(const std::vector<std::string> &values)
    {
        std::ostringstream output;
        output << "{ ";
        for (std::size_t index = 0; index < values.size(); ++index)
        {
            if (index != 0) output << ", ";
            output << ValueExpression(values[index]);
        }
        output << " }";
        return output.str();
    }

    bool Tokenize(const std::string &source, std::vector<Line> &lines,
                  std::string *error, const std::string &path) const
    {
        lines.clear();
        Line current;
        std::size_t lineNumber = 1;
        std::size_t tokenCount = 0;
        bool inBlockComment = false;
        bool inQuote = false;
        char quote = '\0';

        const auto finishLine = [&]()
        {
            if (!current.tokens.empty())
                lines.push_back(std::move(current));
            current = {};
            current.number = lineNumber;
        };
        current.number = lineNumber;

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

            if (!inQuote && character == '/' && next == '*')
            {
                inBlockComment = true;
                index += 2;
                continue;
            }
            if (!inQuote && character == '/' && next == '/')
            {
                while (index < source.size() && source[index] != '\n') ++index;
                continue;
            }
            if (character == '\n' && !inQuote)
            {
                ++lineNumber;
                finishLine();
                ++index;
                continue;
            }
            if ((character == '\r' || character == ' ' || character == '\t' ||
                 character == '\f' || character == '\v') && !inQuote)
            {
                ++index;
                continue;
            }

            std::string token;
            if (character == '"' || character == '\'')
            {
                quote = character;
                inQuote = true;
                ++index;
                while (index < source.size())
                {
                    const char value = source[index++];
                    if (value == quote)
                    {
                        inQuote = false;
                        quote = '\0';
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
                        if (value == '\n') ++lineNumber;
                        token.push_back(value);
                    }
                }
                if (inQuote)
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
                current.tokens.push_back(std::move(token));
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

    bool ReadConFile(const std::string &path, std::string &contents, bool &looseFile) const
    {
        std::vector<std::uint8_t> bytes;
        if (fileSystem_.ReadFile(path, bytes))
        {
            looseFile = true;
        } else if (fileSystem_.ReadGroupEntry(path, bytes))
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

        Source source;
        source.path = path;
        source.outputPath = MakeOutputPath(path);
        if (!Tokenize(contents, source.lines, error, path)) return false;

        active_.insert(key);
        if (looseFile) looseSources_.insert(path);
        for (const Line &line : source.lines)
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
            bool includedLoose = false;
            if (!ReadConFile(includePath, includedContents, includedLoose))
            {
                if (error) *error = path + ":" + std::to_string(line.number) +
                    ": included CON file '" + includePath + "' could not be read";
                active_.erase(key);
                return false;
            }
            if (!Visit(includePath, std::move(includedContents), includedLoose, error))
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

    static bool IsKnownCommand(const std::string &command)
    {
        static const std::set<std::string> Commands = {
            "definelevelname", "actor", "addammo", "ifrnd", "enda",
            "ifcansee", "ifhitweapon", "action", "ifpdistl", "ifpdistg",
            "else", "strength", "break", "shoot", "palfrom", "sound",
            "fall", "state", "ends", "define", "ifai", "killit",
            "addweapon", "ai", "addphealth", "ifdead", "ifsquished",
            "sizeto", "spawn", "move", "ifwasweapon", "ifaction",
            "ifactioncount", "resetactioncount", "debris", "pstomp",
            "cstat", "ifmove", "resetplayer", "ifonwater", "ifinwater",
            "ifcanshoottarget", "ifcount", "resetcount", "addinventory",
            "ifactornotstayput", "hitradius", "ifp", "count", "ifactor",
            "music", "include", "ifstrength", "definesound", "guts",
            "ifspawnedby", "gamestartup", "wackplayer", "ifgapzl",
            "ifhitspace", "ifoutside", "ifmultiplayer", "operate",
            "ifinspace", "debug", "endofgame", "ifbulletnear", "ifrespawn",
            "iffloordistl", "ifceilingdistl", "spritepal", "ifpinventory",
            "betaname", "cactor", "ifphealthl", "definequote", "quote",
            "ifinouterspace", "ifnotmoving", "respawnhitag", "tip",
            "ifspritepal", "money", "soundonce", "addkills", "stopsound",
            "ifawayfromwall", "ifcanseetarget", "globalsound", "lotsofglass",
            "ifgotweaponce", "getlastpal", "pkick", "mikesnd", "useractor",
            "sizeat", "addstrength", "cstator", "mail", "paper", "tossweapon",
            "sleeptime", "nullop", "definevolumename", "defineskillname",
            "ifnosounds", "clipdist", "ifangdiffl",
            "gamevar", "gamearray", "set", "add", "sub", "mul", "div",
            "mod", "and", "or", "xor", "setvar", "addvar", "subvar",
            "mulvar", "divvar", "modvar", "andvar", "orvar", "xorvar",
            "shiftvarl", "shiftvarr", "setarray", "getarray", "resizearray",
            "getarraysize", "copyarray", "setarraysequence", "getarraysequence",
            "ifvarl", "ifvarg", "ifvare", "ifvarn", "ifvarand", "ifvaror", "ifvarxor"
        };
        return Commands.find(command) != Commands.end();
    }

    static bool IsCondition(const std::string &command)
    {
        static const std::set<std::string> Conditions = {
            "ifrnd", "ifcansee", "ifhitweapon", "ifpdistl", "ifpdistg",
            "ifai", "ifaction", "ifactioncount", "ifwasweapon", "ifmove",
            "ifcount", "ifactor", "ifstrength", "ifspawnedby", "ifgapzl",
            "ifhitspace", "ifoutside", "ifmultiplayer", "ifinspace",
            "ifbulletnear", "ifrespawn", "iffloordistl", "ifceilingdistl",
            "ifp", "ifactornotstayput", "ifonwater", "ifinwater",
            "ifcanshoottarget", "ifpinventory", "ifinouterspace",
            "ifnotmoving", "ifspritepal", "ifphealthl", "ifnosounds",
            "ifawayfromwall", "ifcanseetarget", "ifgotweaponce", "ifangdiffl",
            "ifdead", "ifsquished", "ifvarl", "ifvarg", "ifvare", "ifvarn",
            "ifvarand", "ifvaror", "ifvarxor"
        };
        return Conditions.find(command) != Conditions.end();
    }

    static bool IsZeroArgumentCommand(const std::string &name)
    {
        static const std::set<std::string> Commands = {
            "enda", "ends", "else", "break", "fall", "killit",
            "resetactioncount", "pstomp", "resetplayer", "resetcount",
            "wackplayer", "ifhitspace", "ifoutside", "operate",
            "ifinspace", "ifbulletnear", "ifrespawn", "ifinouterspace",
            "ifnotmoving", "respawnhitag", "tip", "ifawayfromwall",
            "ifcanseetarget", "getlastpal", "pkick", "mikesnd",
            "tossweapon", "nullop", "ifnosounds", "ifcansee",
            "ifhitweapon", "ifdead", "ifsquished", "ifcanshoottarget",
            "ifactornotstayput", "ifmultiplayer", "ifonwater", "ifinwater"
        };
        return Commands.find(name) != Commands.end();
    }

    static std::size_t RequiredArguments(const std::string &name)
    {
        static const std::map<std::string, std::size_t> Counts = {
            { "ifrnd", 1 }, { "ifpdistl", 1 }, { "ifpdistg", 1 },
            { "ifai", 1 }, { "ifaction", 1 }, { "ifactioncount", 1 },
            { "ifwasweapon", 1 }, { "ifmove", 1 }, { "ifcount", 1 },
            { "ifactor", 1 }, { "ifstrength", 1 }, { "ifspawnedby", 1 },
            { "ifgapzl", 1 }, { "ifangdiffl", 1 }, { "iffloordistl", 1 },
            { "ifceilingdistl", 1 }, { "ifspritepal", 1 }, { "ifphealthl", 1 },
            { "ifgotweaponce", 1 }, { "ifvarl", 2 }, { "ifvarg", 2 },
            { "ifvare", 2 }, { "ifvarn", 2 }, { "ifvarand", 2 },
            { "ifvaror", 2 }, { "ifvarxor", 2 }, { "addammo", 2 }, { "addweapon", 2 },
            { "addinventory", 2 }, { "debris", 2 }, { "guts", 2 },
            { "money", 1 }, { "mail", 1 }, { "paper", 1 }, { "sizeat", 2 },
            { "sizeto", 2 }, { "hitradius", 5 }, { "addphealth", 1 },
            { "addstrength", 1 }, { "strength", 1 }, { "shoot", 1 },
            { "spawn", 1 }, { "cstat", 1 }, { "cstator", 1 },
            { "clipdist", 1 }, { "spritepal", 1 }, { "cactor", 1 },
            { "count", 1 }, { "sleeptime", 1 }, { "debug", 1 },
            { "endofgame", 1 }, { "addkills", 1 }, { "ifpinventory", 2 },
            { "quote", 1 }, { "sound", 1 }, { "soundonce", 1 },
            { "stopsound", 1 }, { "globalsound", 1 }, { "lotsofglass", 1 },
            { "ifphealthl", 1 }, { "wackplayer", 0 }, { "palfrom", 4 },
            { "ifp", 1 }, { "ifonwater", 0 }, { "ifinwater", 0 },
            { "ifcansee", 0 }, { "ifhitweapon", 0 }, { "ifdead", 0 },
            { "ifsquished", 0 }, { "ifcanshoottarget", 0 },
            { "ifactornotstayput", 0 }, { "ifmultiplayer", 0 },
            { "ifinspace", 0 }, { "ifbulletnear", 0 }, { "ifrespawn", 0 },
            { "ifinouterspace", 0 }, { "ifnotmoving", 0 }, { "ifnosounds", 0 },
            { "ifawayfromwall", 0 }, { "ifcanseetarget", 0 },
            { "getlastpal", 0 }, { "pkick", 0 }, { "mikesnd", 0 },
            { "tossweapon", 0 }, { "fall", 0 }, { "break", 0 },
            { "killit", 0 }, { "operate", 0 }, { "resetplayer", 0 },
            { "resetcount", 0 }, { "resetactioncount", 0 }, { "pstomp", 0 },
            { "tip", 0 }, { "respawnhitag", 0 }, { "nullop", 0 },
            { "gamevar", 3 }, { "gamearray", 2 }, { "set", 2 }, { "add", 2 },
            { "sub", 2 }, { "mul", 2 }, { "div", 2 }, { "mod", 2 },
            { "and", 2 }, { "or", 2 }, { "xor", 2 }, { "setvar", 2 },
            { "addvar", 2 }, { "subvar", 2 }, { "mulvar", 2 }, { "divvar", 2 },
            { "modvar", 2 }, { "andvar", 2 }, { "orvar", 2 }, { "xorvar", 2 },
            { "shiftvarl", 2 }, { "shiftvarr", 2 }, { "setarray", 3 },
            { "getarray", 3 }, { "resizearray", 2 }, { "getarraysize", 2 },
            { "copyarray", 5 }, { "setarraysequence", 2 }, { "getarraysequence", 2 },
            { "copy", 3 }, { "if", 1 }
        };
        const auto found = Counts.find(name);
        return found == Counts.end() ? 0 : found->second;
    }

    bool Parse(const Source &source, std::vector<Node> &nodes, std::string *error) const
    {
        std::size_t index = 0;
        if (!ParseSequence(source, index, nodes, {}, true, error)) return false;
        if (index != source.lines.size())
        {
            if (error) *error = source.path + ":" +
                std::to_string(source.lines[index].number) + ": unexpected closing block";
            return false;
        }
        return true;
    }

    bool ParseBody(const Source &source, std::size_t &index,
                   std::vector<Node> &body, const std::string &terminator,
                   bool globalScope, std::string *error) const
    {
        if (index >= source.lines.size())
        {
            if (error) *error = source.path + ": expected a body before end of file";
            return false;
        }

        if (!source.lines[index].tokens.empty() &&
            source.lines[index].tokens.front() == "{")
        {
            ++index;
            if (!ParseSequence(source, index, body, "}", globalScope, error)) return false;
            if (index >= source.lines.size() ||
                source.lines[index].tokens.empty() ||
                source.lines[index].tokens.front() != "}")
            {
                if (error) *error = source.path + ": missing }";
                return false;
            }
            ++index;
            return true;
        }

        if (index < source.lines.size() &&
            source.lines[index].tokens.size() >= 2 &&
            source.lines[index].tokens[0] == "{" &&
            source.lines[index].tokens[1] != "}")
        {
            if (error) *error = source.path + ":" +
                std::to_string(source.lines[index].number) +
                ": put the opening brace on its own line";
            return false;
        }

        if (index < source.lines.size() &&
            !source.lines[index].tokens.empty() &&
            source.lines[index].tokens.front() == terminator)
        {
            if (error) *error = source.path + ":" +
                std::to_string(source.lines[index].number) +
                ": expected a command before " + terminator;
            return false;
        }

        Node node;
        if (!ParseNode(source, index, node, globalScope, error)) return false;
        body.push_back(std::move(node));
        return true;
    }

    bool ParseSequence(const Source &source, std::size_t &index,
                       std::vector<Node> &nodes, const std::string &terminator,
                       bool globalScope, std::string *error) const
    {
        while (index < source.lines.size())
        {
            const Line &line = source.lines[index];
            if (line.tokens.empty())
            {
                ++index;
                continue;
            }

            const std::string command = Lowercase(line.tokens.front());
            if (!terminator.empty() && command == Lowercase(terminator))
                return true;
            if (command == "}")
                return true;
            if (command == "enda" || command == "ends")
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": unexpected " + command;
                return false;
            }

            if (command == "{")
            {
                ++index;
                Node block;
                block.type = NodeType::Block;
                if (!ParseSequence(source, index, block.children, "}", globalScope, error))
                    return false;
                if (index >= source.lines.size() || source.lines[index].tokens.empty() ||
                    source.lines[index].tokens.front() != "}")
                {
                    if (error) *error = source.path + ":" +
                        std::to_string(line.number) + ": missing }";
                    return false;
                }
                ++index;
                nodes.push_back(std::move(block));
                continue;
            }

            Node node;
            if (!ParseNode(source, index, node, globalScope, error)) return false;
            nodes.push_back(std::move(node));
        }

        if (!terminator.empty())
        {
            if (error) *error = source.path + ": missing " + terminator;
            return false;
        }
        return true;
    }

    bool ParseNode(const Source &source, std::size_t &index,
                   Node &node, bool globalScope, std::string *error) const
    {
        const Line &line = source.lines[index];
        if (line.tokens.empty()) return false;

        node.command = Lowercase(line.tokens.front());
        node.line = line.number;
        std::vector<std::string> tokens(line.tokens.begin() + 1, line.tokens.end());
        const bool opensInlineBlock = !tokens.empty() && tokens.back() == "{";
        if (opensInlineBlock) tokens.pop_back();

        if (globalScope && (node.command == "actor" || node.command == "useractor"))
        {
            node.type = NodeType::Actor;
            std::size_t offset = 0;
            if (node.command == "useractor")
            {
                if (tokens.size() < 2)
                {
                    if (error) *error = source.path + ":" + std::to_string(line.number) +
                        ": useractor needs an actor type and tile number";
                    return false;
                }
                node.actorType = tokens[0];
                offset = 1;
            }
            if (tokens.size() <= offset || tokens.size() > offset + 20)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": actor header has an invalid number of parameters";
                return false;
            }
            node.arguments.assign(tokens.begin() + static_cast<std::ptrdiff_t>(offset), tokens.end());
            ++index;
            if (!ParseSequence(source, index, node.children, "enda", false, error)) return false;
            if (index >= source.lines.size() ||
                Lowercase(source.lines[index].tokens.front()) != "enda")
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": actor is missing enda";
                return false;
            }
            ++index;
            return true;
        }

        if (globalScope && node.command == "state")
        {
            if (tokens.size() != 1)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": state needs one name";
                return false;
            }
            node.type = NodeType::State;
            node.arguments = std::move(tokens);
            ++index;
            if (!ParseSequence(source, index, node.children, "ends", false, error)) return false;
            if (index >= source.lines.size() ||
                Lowercase(source.lines[index].tokens.front()) != "ends")
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": state is missing ends";
                return false;
            }
            ++index;
            return true;
        }

        if (node.command == "if" || IsCondition(node.command))
        {
            node.type = NodeType::Conditional;
            if (node.command == "if")
                node.arguments = { Join(tokens) };
            else if (node.command == "ifvarl" || node.command == "ifvarg" ||
                     node.command == "ifvare" || node.command == "ifvarn" ||
                     node.command == "ifvarand" || node.command == "ifvaror" ||
                     node.command == "ifvarxor")
                node.arguments = tokens.size() >= 2
                    ? std::vector<std::string>{ tokens[0], Join(tokens, 1) }
                    : std::move(tokens);
            else
                node.arguments = std::move(tokens);
            const std::size_t required = RequiredArguments(node.command);
            if (node.arguments.size() < required)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": " + node.command + " has too few parameters";
                return false;
            }
            ++index;
            if (opensInlineBlock)
            {
                if (!ParseSequence(source, index, node.children, "}", globalScope, error))
                    return false;
                if (index >= source.lines.size() || source.lines[index].tokens.empty() ||
                    source.lines[index].tokens.front() != "}")
                {
                    if (error) *error = source.path + ":" + std::to_string(line.number) +
                        ": conditional block is missing }";
                    return false;
                }
                ++index;
            } else if (!ParseBody(source, index, node.children, "else", globalScope, error))
                return false;
            if (index < source.lines.size() && !source.lines[index].tokens.empty() &&
                Lowercase(source.lines[index].tokens.front()) == "else")
            {
                const Line elseLine = source.lines[index++];
                const bool elseInline = elseLine.tokens.size() > 1 &&
                    elseLine.tokens.back() == "{";
                if (elseInline)
                {
                    if (!ParseSequence(source, index, node.alternate, "}", globalScope, error))
                        return false;
                    if (index >= source.lines.size() || source.lines[index].tokens.empty() ||
                        source.lines[index].tokens.front() != "}")
                    {
                        if (error) *error = source.path + ":" +
                            std::to_string(elseLine.number) + ": else block is missing }";
                        return false;
                    }
                    ++index;
                } else if (!ParseBody(source, index, node.alternate, {}, globalScope, error))
                    return false;
            }
            return true;
        }

        ++index;
        if (!globalScope && (node.command == "state" || node.command == "action" ||
            node.command == "move" || node.command == "ai"))
        {
            node.type = NodeType::Command;
            node.arguments = std::move(tokens);
            return true;
        }

        if (globalScope && node.command == "define")
        {
            if (tokens.size() < 2)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": define needs a name and a value";
                return false;
            }
            node.type = NodeType::Definition;
            node.arguments = { tokens[0], Join(tokens, 1) };
            return true;
        }
        if (globalScope && node.command == "gamevar")
        {
            if (tokens.size() < 3)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": gamevar needs a name, initial value and flags";
                return false;
            }
            node.type = NodeType::VariableDefinition;
            const std::vector<std::string> initial(tokens.begin() + 1, tokens.end() - 1);
            node.arguments = { tokens[0], Join(initial), tokens.back() };
            return true;
        }
        if (globalScope && node.command == "gamearray")
        {
            if (tokens.size() < 2 || tokens.size() > 3)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": gamearray needs a name, size and optional flags";
                return false;
            }
            node.type = NodeType::ArrayDefinition;
            const std::vector<std::string> sizeTokens(tokens.begin() + 1,
                tokens.size() > 2 ? tokens.end() - 1 : tokens.end());
            node.arguments = { tokens[0], Join(sizeTokens),
                               tokens.size() > 2 ? tokens.back() : "0" };
            return true;
        }
        if (globalScope && (node.command == "action" || node.command == "move" || node.command == "ai"))
        {
            if (tokens.empty())
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": " + node.command + " needs a name";
                return false;
            }
            node.type = node.command == "action" ? NodeType::Action :
                (node.command == "move" ? NodeType::Move : NodeType::Ai);
            node.arguments = std::move(tokens);
            const std::size_t maximum = node.type == NodeType::Action ? 6u :
                (node.type == NodeType::Move ? 3u : 4u);
            if (node.arguments.size() > maximum)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": " + node.command + " has too many parameters";
                return false;
            }
            return true;
        }
        if (globalScope && node.command == "gamestartup")
        {
            node.type = NodeType::Startup;
            node.arguments = std::move(tokens);
            if (node.arguments.size() != 30)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": gamestartup needs exactly 30 values";
                return false;
            }
            return true;
        }
        if (globalScope && (node.command == "definequote" ||
            node.command == "definevolumename" || node.command == "defineskillname" ||
            node.command == "betaname"))
        {
            node.type = NodeType::TextDefinition;
            node.arguments = std::move(tokens);
            if (node.command != "betaname" && node.arguments.size() < 2)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": " + node.command + " needs an index and text";
                return false;
            }
            if (node.command == "betaname" && node.arguments.empty())
                node.arguments.push_back("");
            return true;
        }
        if (globalScope && node.command == "definesound")
        {
            node.type = NodeType::SoundDefinition;
            node.arguments = std::move(tokens);
            if (node.arguments.size() != 7)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": definesound needs a number, filename and five sound settings";
                return false;
            }
            return true;
        }
        if (globalScope && node.command == "definelevelname")
        {
            node.type = NodeType::LevelDefinition;
            node.arguments = std::move(tokens);
            if (node.arguments.size() < 6)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": definelevelname needs volume, level, filename, par time, designer time and title";
                return false;
            }
            return true;
        }
        if (globalScope && node.command == "music")
        {
            node.type = NodeType::MusicDefinition;
            node.arguments = std::move(tokens);
            if (node.arguments.empty() || node.arguments.size() > 11)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": music needs a volume index and up to ten track names";
                return false;
            }
            return true;
        }
        if (node.command == "include")
        {
            if (tokens.size() != 1)
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": include expects exactly one file name";
                return false;
            }
            const std::string parent = ParentPath(source.path);
            const std::string combined = parent.empty()
                ? tokens[0] : parent + "/" + tokens[0];
            std::string includePath;
            if (!NormalizePath(combined, includePath) || !IsConFile(includePath))
            {
                if (error) *error = source.path + ":" + std::to_string(line.number) +
                    ": include path is invalid";
                return false;
            }
            node.type = NodeType::Include;
            node.arguments.push_back(MakeOutputPath(includePath));
            return true;
        }

        if (!IsKnownCommand(node.command))
        {
            if (error) *error = source.path + ":" + std::to_string(line.number) +
                ": unknown CON command '" + node.command + "'";
            return false;
        }
        node.type = NodeType::Command;
        node.arguments = std::move(tokens);
        if ((node.command == "set" || node.command == "add" || node.command == "sub" ||
             node.command == "mul" || node.command == "div" || node.command == "mod" ||
             node.command == "and" || node.command == "or" || node.command == "xor" ||
             node.command == "setvar" || node.command == "addvar" || node.command == "subvar" ||
             node.command == "mulvar" || node.command == "divvar" || node.command == "modvar" ||
             node.command == "andvar" || node.command == "orvar" || node.command == "xorvar" ||
             node.command == "shiftvarl" || node.command == "shiftvarr") &&
            node.arguments.size() >= 2)
            node.arguments = { node.arguments[0], Join(node.arguments, 1) };
        else if ((node.command == "setarray" || node.command == "getarray") &&
                 node.arguments.size() >= 3)
            node.arguments = { node.arguments[0], node.arguments[1], Join(node.arguments, 2) };
        else if ((node.command == "resizearray" || node.command == "getarraysize") &&
                 node.arguments.size() >= 2)
            node.arguments = { node.arguments[0], Join(node.arguments, 1) };
        const std::size_t required = RequiredArguments(node.command);
        if (node.arguments.size() < required)
        {
            if (error) *error = source.path + ":" + std::to_string(line.number) +
                ": " + node.command + " has too few parameters";
            return false;
        }
        if (IsZeroArgumentCommand(node.command) && !node.arguments.empty())
        {
            if (error) *error = source.path + ":" + std::to_string(line.number) +
                ": " + node.command + " does not accept parameters";
            return false;
        }
        return true;
    }

    static long NumberValue(const std::string &value)
    {
        try
        {
            return std::stol(value);
        } catch (...)
        {
            return 0;
        }
    }

    static void EmitNodes(std::ostringstream &output, const std::vector<Node> &nodes,
                          std::size_t indent, const std::string &context)
    {
        const std::string pad(indent, ' ');
        for (const Node &node : nodes)
        {
            switch (node.type)
            {
            case NodeType::Definition:
                output << pad << "CON.define(" << LuaString(node.arguments[0]) << ", "
                       << ValueExpression(node.arguments[1]) << ")\n";
                break;
            case NodeType::VariableDefinition:
                output << pad << "CON.define_variable(" << LuaString(node.arguments[0])
                       << ", " << ValueExpression(node.arguments[1]) << ", "
                       << ValueExpression(node.arguments[2]) << ")\n";
                break;
            case NodeType::ArrayDefinition:
                output << pad << "CON.define_array(" << LuaString(node.arguments[0])
                       << ", " << ValueExpression(node.arguments[1]) << ", "
                       << ValueExpression(node.arguments[2]) << ")\n";
                break;
            case NodeType::Actor:
            {
                output << pad << "CON.register_actor("
                       << ValueExpression(node.arguments[0]) << ", "
                       << "CON.actor_type(" << LuaString(node.actorType) << "), "
                       << (node.arguments.size() > 1 ? ValueExpression(node.arguments[1]) : "0")
                       << ", " << (node.arguments.size() > 2 ? LuaString(node.arguments[2]) : "nil")
                       << ", " << (node.arguments.size() > 3 ? LuaString(node.arguments[3]) : "nil")
                       << ", " << (node.arguments.size() > 4 ? "CON.mask(" +
                            ValueList(std::vector<std::string>(
                                node.arguments.begin() + 4, node.arguments.end())) + ")" : "0")
                       << ", function(ctx)\n";
                EmitNodes(output, node.children, indent + 4, "ctx");
                output << pad << "end)\n";
                break;
            }
            case NodeType::State:
                output << pad << "CON.register_state(" << LuaString(node.arguments[0])
                       << ", function(ctx)\n";
                EmitNodes(output, node.children, indent + 4, "ctx");
                output << pad << "end)\n";
                break;
            case NodeType::Action:
                output << pad << "CON.register_action(" << LuaString(node.arguments[0])
                       << ", " << ValueList(std::vector<std::string>(
                            node.arguments.begin() + 1, node.arguments.end())) << ")\n";
                break;
            case NodeType::Move:
                output << pad << "CON.register_move(" << LuaString(node.arguments[0])
                       << ", " << ValueList(std::vector<std::string>(
                            node.arguments.begin() + 1, node.arguments.end())) << ")\n";
                break;
            case NodeType::Ai:
                output << pad << "CON.register_ai(" << LuaString(node.arguments[0])
                       << ", " << ValueList(std::vector<std::string>(
                            node.arguments.begin() + 1, node.arguments.end())) << ")\n";
                break;
            case NodeType::Include:
                output << pad << "CON.include(" << LuaString(node.arguments[0]) << ")\n";
                break;
            case NodeType::Startup:
                output << pad << "CON.startup(" << ValueList(node.arguments) << ")\n";
                break;
            case NodeType::TextDefinition:
                if (node.command == "betaname")
                    output << pad << "CON.set_beta_name(" << LuaString(Join(node.arguments)) << ")\n";
                else
                    output << pad << "CON.text_definition(" << LuaString(node.command) << ", "
                           << ValueExpression(node.arguments[0]) << ", "
                           << LuaString(Join(node.arguments, 1)) << ")\n";
                break;
            case NodeType::SoundDefinition:
                output << pad << "CON.sound_definition(" << ValueExpression(node.arguments[0])
                       << ", " << LuaString(node.arguments[1]) << ", "
                       << ValueList(std::vector<std::string>(
                            node.arguments.begin() + 2, node.arguments.end())) << ")\n";
                break;
            case NodeType::LevelDefinition:
                output << pad << "CON.level_definition(" << ValueExpression(node.arguments[0])
                       << ", " << ValueExpression(node.arguments[1]) << ", "
                       << LuaString(node.arguments[2]) << ", "
                       << ValueExpression(node.arguments[3]) << ", "
                       << ValueExpression(node.arguments[4]) << ", "
                       << LuaString(Join(node.arguments, 5)) << ")\n";
                break;
            case NodeType::MusicDefinition:
                output << pad << "CON.music_definition(" << ValueExpression(node.arguments[0])
                       << ", " << ValueList(std::vector<std::string>(
                            node.arguments.begin() + 1, node.arguments.end())) << ")\n";
                break;
            case NodeType::Conditional:
            {
                std::string arguments;
                if (node.command == "if")
                    arguments = "{ " + ContextValueExpression(node.arguments[0], context) + " }";
                else if (node.command == "ifp")
                    arguments = "CON.mask(" + ContextValueList(node.arguments, context) + ", " +
                        context + ")";
                else if (node.command == "ifvarl" || node.command == "ifvarg" ||
                         node.command == "ifvare" || node.command == "ifvarn" ||
                         node.command == "ifvarand" || node.command == "ifvaror" ||
                         node.command == "ifvarxor")
                    arguments = "{ " + LuaString(node.arguments[0]) + ", " +
                        ContextValueExpression(node.arguments[1], context) + " }";
                else
                    arguments = ContextValueList(node.arguments, context);
                output << pad << "if CON.test(" << context << ", " << LuaString(node.command)
                       << ", " << arguments << ") then\n";
                EmitNodes(output, node.children, indent + 4, context);
                if (!node.alternate.empty())
                {
                    output << pad << "else\n";
                    EmitNodes(output, node.alternate, indent + 4, context);
                }
                output << pad << "end\n";
                break;
            }
            case NodeType::Command:
            {
                if (node.command == "break")
                {
                    output << pad << "return\n";
                    break;
                }
                if (node.command == "move" && node.arguments.size() >= 2)
                {
                    output << pad << "CON.command(" << context << ", \"move\", { "
                           << ContextValueExpression(node.arguments[0], context) << ", CON.mask("
                           << ContextValueList(std::vector<std::string>(
                                node.arguments.begin() + 1, node.arguments.end()), context)
                           << ", " << context << ") })\n";
                } else if (node.command == "set" || node.command == "add" ||
                           node.command == "sub" || node.command == "mul" ||
                           node.command == "div" || node.command == "mod" ||
                           node.command == "and" || node.command == "or" ||
                           node.command == "xor" || node.command == "setvar" ||
                           node.command == "addvar" || node.command == "subvar" ||
                           node.command == "mulvar" || node.command == "divvar" ||
                           node.command == "modvar" || node.command == "andvar" ||
                           node.command == "orvar" || node.command == "xorvar" ||
                           node.command == "shiftvarl" || node.command == "shiftvarr")
                {
                    output << pad << "CON.command(" << context << ", " << LuaString(node.command)
                           << ", { " << LuaString(node.arguments[0]) << ", "
                           << ContextValueExpression(node.arguments[1], context) << " })\n";
                } else if (node.command == "setarray")
                {
                    output << pad << "CON.command(" << context << ", \"setarray\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << ContextValueExpression(node.arguments[1], context) << ", "
                           << ContextValueExpression(node.arguments[2], context) << " })\n";
                } else if (node.command == "getarray")
                {
                    output << pad << "CON.command(" << context << ", \"getarray\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << LuaString(node.arguments[1]) << ", "
                           << ContextValueExpression(node.arguments[2], context) << " })\n";
                } else if (node.command == "resizearray")
                {
                    output << pad << "CON.command(" << context << ", \"resizearray\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << ContextValueExpression(node.arguments[1], context) << " })\n";
                } else if (node.command == "getarraysize")
                {
                    output << pad << "CON.command(" << context << ", \"getarraysize\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << LuaString(node.arguments[1]) << " })\n";
                } else if (node.command == "setarraysequence" ||
                           node.command == "getarraysequence")
                {
                    output << pad << "CON.command(" << context << ", " << LuaString(node.command)
                           << ", { " << LuaString(node.arguments[0]) << ", "
                           << ContextValueExpression(node.arguments[1], context);
                    for (std::size_t index = 2; index < node.arguments.size(); ++index)
                        output << ", " << LuaString(node.arguments[index]);
                    output << " })\n";
                } else if (node.command == "copy")
                {
                    output << pad << "CON.command(" << context << ", \"copy\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << LuaString(node.arguments[1]) << ", "
                           << ContextValueExpression(node.arguments[2], context) << " })\n";
                } else if (node.command == "copyarray")
                {
                    output << pad << "CON.command(" << context << ", \"copyarray\", { "
                           << LuaString(node.arguments[0]) << ", "
                           << ContextValueExpression(node.arguments[1], context) << ", "
                           << LuaString(node.arguments[2]) << ", "
                           << ContextValueExpression(node.arguments[3], context) << ", "
                           << ContextValueExpression(node.arguments[4], context) << " })\n";
                } else
                {
                    output << pad << "CON.command(" << context << ", " << LuaString(node.command)
                           << ", " << ContextValueList(node.arguments, context) << ")\n";
                }
                if (node.command == "killit") output << pad << "return\n";
                break;
            }
            case NodeType::Block:
                EmitNodes(output, node.children, indent, context);
                break;
            }
        }
    }

    std::string GeneratePluto(const Source &source, const std::vector<Node> &nodes) const
    {
        std::ostringstream output;
        output << "-- Generated from an original CON source file. Do not edit.\n";
        output << "CON.register_file({ name = " << LuaString(source.path) << ", lines = {\n";
        for (const Line &line : source.lines)
        {
            output << "    { line = " << line.number << ", tokens = {";
            for (std::size_t index = 0; index < line.tokens.size(); ++index)
            {
                if (index != 0) output << ", ";
                output << LuaString(line.tokens[index]);
            }
            output << "} },\n";
        }
        output << "} })\n";
        EmitNodes(output, nodes, 0, "ctx");
        return output.str();
    }

    std::string GenerateManifest() const
    {
        std::ostringstream output;
        output << "-- Generated CON import manifest. Do not edit.\n";
        output << "CON.import_version = 2\n";
        output << "CON.roots = {\n";
        for (const std::string &root : rootOutputs_)
            output << "    " << LuaString(root) << ",\n";
        output << "}\n";
        return output.str();
    }

    void RemoveGeneratedFiles(const std::vector<std::string> &paths) const
    {
        for (const std::string &path : paths)
            fileSystem_.DeleteFile(path);
    }

    static constexpr std::size_t MaximumSourceFileSize = 4u * 1024u * 1024u;
    static constexpr std::size_t MaximumTotalSourceSize = 16u * 1024u * 1024u;
    static constexpr std::size_t MaximumSourceFiles = 64;
    static constexpr std::size_t MaximumTokensPerFile = 500000;

    const BuildFileSystem &fileSystem_;
    std::vector<Source> sources_;
    std::vector<std::string> rootOutputs_;
    std::set<std::string> active_;
    std::set<std::string> completed_;
    std::set<std::string> looseSources_;
    std::vector<std::string> deletionWarnings_;
    std::size_t totalSourceSize_ = 0;
};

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
        const std::string manifest(existingManifest.begin(), existingManifest.end());
        if (manifest.find("CON.import_version = 2") != std::string::npos)
        {
            if (error) error->clear();
            return true;
        }
        // Older generated files contain token records only. Rebuild them from
        // the original CON sources instead of treating that cache as executable.
    }

    Duke3DConCompilation conversion(*imports.fileSystem);
    return conversion.Run(error);
}
