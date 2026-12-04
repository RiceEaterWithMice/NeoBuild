#include "EditorUi.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <system_error>

namespace fs = std::filesystem;

void EditorUi::DrawGameFolderPicker()
{
    if (openGameFolderPopup_)
    {
        ImGui::OpenPopup("Browse game folder");
        openGameFolderPopup_ = false;
    }

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
        ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(620.0f, 460.0f), ImGuiCond_Appearing);
    bool open = true;
    if (!ImGui::BeginPopupModal("Browse game folder", &open))
        return;

    ImGui::TextUnformatted("Choose a folder with TILES000.ART or a GRP archive.");
    char pathBuffer[1024];
    std::snprintf(pathBuffer, sizeof pathBuffer, "%s", dialogDirectory_.string().c_str());
    if (ImGui::SetNextItemWidth(-1.0f), ImGui::InputText("Folder path", pathBuffer,
        sizeof pathBuffer, ImGuiInputTextFlags_EnterReturnsTrue))
    {
        const fs::path entered = fs::u8path(pathBuffer);
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
            dialogDirectory_ = entered;
        else
            Post("Not a folder: " + entered.string());
    }

    if (ImGui::Button("Go"))
    {
        const fs::path entered = fs::u8path(pathBuffer);
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
            dialogDirectory_ = entered;
        else
            Post("Not a folder: " + entered.string());
    }
    ImGui::SameLine();
    if (ImGui::Button("Up"))
    {
        const fs::path parent = dialogDirectory_.parent_path();
        if (!parent.empty() && parent != dialogDirectory_)
            dialogDirectory_ = parent;
    }
    ImGui::SameLine();
    if (ImGui::Button("Home"))
    {
        if (const char *home = std::getenv("HOME"))
            dialogDirectory_ = fs::u8path(home);
#if defined(_WIN32)
        else if (const char *profile = std::getenv("USERPROFILE"))
            dialogDirectory_ = fs::u8path(profile);
#endif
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
        const std::string label = "[" + directory.filename().string() + "]";
        if (ImGui::Selectable(label.c_str(), false))
            dialogDirectory_ = directory;
    }
    ImGui::EndChild();

    if (ImGui::Button("Use this folder"))
    {
        EditorDataCandidate candidate;
        std::string error;
        if (!EditorDataDiscovery::Inspect(dialogDirectory_, candidate))
            error = "No TILES000.ART or GRP archive was found in " + dialogDirectory_.string();
        else if (!dataLoader_ || !dataLoader_(candidate, &error))
        {
            if (error.empty())
                error = "Could not load game folder " + dialogDirectory_.string();
        }

        if (error.empty())
        {
            Post("Game folder: " + candidate.directory.string() + " (" + candidate.label + ")");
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
