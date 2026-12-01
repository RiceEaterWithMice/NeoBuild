#include "Duke3DSettings.h"

#include "Duke3DDataFile.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <vector>

bool Duke3DSettings::Load(const BuildGameImports &imports, std::string *error)
{
    std::string source;
    if (!Duke3DReadTextFile(imports, "DUKE3D.CFG", source)) return true;
    return LoadFromText(source, error);
}

bool Duke3DSettings::Save(const BuildGameImports &imports, std::string *error) const
{
    if (!imports.fileSystem)
    {
        if (error) *error = "engine file service is not available";
        return false;
    }

    const std::string text = ToText();
    const std::vector<std::uint8_t> bytes(text.begin(), text.end());
    if (!imports.fileSystem->WriteFile("DUKE3D.CFG", bytes))
    {
        if (error) *error = "could not write DUKE3D.CFG";
        return false;
    }
    return true;
}

bool Duke3DSettings::LoadFromText(const std::string &source, std::string *error)
{
    if (source.size() > 16u * 1024u)
    {
        if (error) *error = "settings file is larger than 16 KiB";
        return false;
    }

    Duke3DSettings parsed;
    std::istringstream input(source);
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line))
    {
        ++lineNumber;
        const std::size_t comment = line.find('#');
        if (comment != std::string::npos) line.erase(comment);
        std::istringstream row(line);
        std::string key;
        if (!(row >> key)) continue;

        if (key == "mouse_sensitivity")
        {
            double value = 0.0;
            if (!(row >> value) || !std::isfinite(value) || value < 0.1 || value > 10.0)
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": sensitivity must be 0.1 through 10";
                return false;
            }
            parsed.mouseSensitivity = value;
        } else if (key == "invert_mouse" || key == "always_run")
        {
            int value = -1;
            if (!(row >> value) || (value != 0 && value != 1))
            {
                if (error) *error = "line " + std::to_string(lineNumber) + ": expected 0 or 1";
                return false;
            }
            if (key == "invert_mouse") parsed.invertMouse = value != 0;
            else parsed.alwaysRun = value != 0;
        } else
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": unknown setting '" + key + "'";
            return false;
        }

        std::string extra;
        if (row >> extra)
        {
            if (error) *error = "line " + std::to_string(lineNumber) + ": unexpected extra value";
            return false;
        }
    }

    mouseSensitivity = parsed.mouseSensitivity;
    invertMouse = parsed.invertMouse;
    alwaysRun = parsed.alwaysRun;
    return true;
}

std::string Duke3DSettings::ToText() const
{
    std::ostringstream output;
    output << "# Duke3DX player settings\n"
           << std::fixed << std::setprecision(2)
           << "mouse_sensitivity " << std::clamp(mouseSensitivity, 0.1, 10.0) << '\n'
           << "invert_mouse " << (invertMouse ? 1 : 0) << '\n'
           << "always_run " << (alwaysRun ? 1 : 0) << '\n';
    return output.str();
}
