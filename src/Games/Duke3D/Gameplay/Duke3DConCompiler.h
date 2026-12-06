#pragma once

#include <SDK/BuildGame.h>

#include <string>

class Duke3DConCompiler final
{
public:
    static constexpr const char *ManifestPath = "Scripts/CON/manifest.pluto";

    // Converts the original CON files once. Loose source files are removed only
    // after every generated Pluto file and the manifest have been written.
    bool Convert(const BuildGameImports &imports, std::string *error = nullptr) const;
};
