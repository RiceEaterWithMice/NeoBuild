#pragma once

#include <SDK/BuildGame.h>

#include <string>

struct Duke3DSettings
{
    double mouseSensitivity = 2.0;
    bool invertMouse = false;
    bool alwaysRun = false;

    bool Load(const BuildGameImports &imports, std::string *error = nullptr);
    bool Save(const BuildGameImports &imports, std::string *error = nullptr) const;
    bool LoadFromText(const std::string &source, std::string *error = nullptr);
    std::string ToText() const;
};
