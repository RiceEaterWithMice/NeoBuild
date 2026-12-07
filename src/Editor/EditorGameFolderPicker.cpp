#include "EditorUi.h"
#include "../Engine/Platform/BuildPlatform.h"
#include "../Engine/Platform/BuildPath.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <system_error>

namespace fs = std::filesystem;

void EditorUi::DrawGameFolderPicker()
{
    if (openGameFolderPopup_)
    {
        const std::string currentPath = BuildPathToUtf8(dialogDirectory_);
        std::snprintf(gameFolderPathBuffer_.data(), gameFolderPathBuffer_.size(),
            "%s", currentPath.c_str());
        ImGui::OpenPopup("Browse game folder");
        openGameFolderPopup_ = false;
    }

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
        ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(620.0f, 460.0f), ImGuiCond_Appearing);
    bool open = true;
    if (!ImGui::BeginPopupModal("Browse game folder", &open))
        return;

    ImGui::TextUnformatted("Choose a game folder. Assets can be in this folder or its Data subfolder.");
    const auto updatePath = [this]()
    {
        const std::string currentPath = BuildPathToUtf8(dialogDirectory_);
        std::snprintf(gameFolderPathBuffer_.data(), gameFolderPathBuffer_.size(),
            "%s", currentPath.c_str());
    };
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputText("Folder path", gameFolderPathBuffer_.data(),
        gameFolderPathBuffer_.size(), ImGuiInputTextFlags_EnterReturnsTrue))
    {
        const fs::path entered = BuildPathFromUtf8(gameFolderPathBuffer_.data());
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
        {
            dialogDirectory_ = entered;
            updatePath();
        } else
            Post("Not a folder: " + BuildPathToUtf8(entered));
    }

    if (ImGui::Button("Go"))
    {
        const fs::path entered = BuildPathFromUtf8(gameFolderPathBuffer_.data());
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
        {
            dialogDirectory_ = entered;
            updatePath();
        } else
            Post("Not a folder: " + BuildPathToUtf8(entered));
    }
    ImGui::SameLine();
    if (ImGui::Button("Up"))
    {
        const fs::path parent = dialogDirectory_.parent_path();
        if (!parent.empty() && parent != dialogDirectory_)
        {
            dialogDirectory_ = parent;
            updatePath();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Home"))
    {
        const std::string home = BuildPlatform::GetEnvironmentVariable("HOME");
        if (!home.empty())
            dialogDirectory_ = BuildPathFromUtf8(home);
#if defined(_WIN32)
        else
        {
            const std::string profile = BuildPlatform::GetEnvironmentVariable("USERPROFILE");
            if (!profile.empty()) dialogDirectory_ = BuildPathFromUtf8(profile);
        }
#endif
        updatePath();
    }

    std::vector<fs::path> directories;
    std::error_code ec;
    for (fs::directory_iterator it(dialogDirectory_,
            fs::directory_options::skip_permission_denied, ec), end;
         !ec && it != end; it.increment(ec))
    {
        std::error_code entryError;
        if (it->is_directory(entryError))
            directories.push_back(it->path());
    }
    std::sort(directories.begin(), directories.end());

    ImGui::BeginChild("GameFolderEntries", ImVec2(0.0f,
        -ImGui::GetFrameHeightWithSpacing() * 2.0f), ImGuiChildFlags_Borders);
    for (const fs::path &directory : directories)
    {
        const std::string label = "[" + BuildPathToUtf8(directory.filename()) + "]";
        if (ImGui::Selectable(label.c_str(), false))
        {
            dialogDirectory_ = directory;
            updatePath();
        }
    }
    ImGui::EndChild();

    if (ImGui::Button("Use this folder"))
    {
        EditorDataCandidate candidate;
        std::string error;
        if (!EditorDataDiscovery::Inspect(dialogDirectory_, candidate))
            error = "No TILES000.ART or GRP archive was found in this folder or its Data subfolder: " + BuildPathToUtf8(dialogDirectory_);
        else if (!dataLoader_ || !dataLoader_(candidate, &error))
        {
            if (error.empty())
                error = "Could not load game folder " + BuildPathToUtf8(dialogDirectory_);
        }

        if (error.empty())
        {
            Post("Game folder: " + BuildPathToUtf8(candidate.directory) + " (" + candidate.label + ")");
            SetStartDirectory(candidate.directory);
            clearTexturesNextFrame_ = true;
            open = false;
        } else
        {
            Post(error);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
        open = false;

    if (!open) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
