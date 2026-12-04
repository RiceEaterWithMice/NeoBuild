/**
 * @file EditorGameFolderPicker.cpp
 * @brief Lets the user choose the game data folder used by the editor.
 */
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
        const std::string currentPath = dialogDirectory_.string();
        std::snprintf(gameFolderPathBuffer_.data(), gameFolderPathBuffer_.size(),
            /**
             * @brief Handles c_str for this part of NeoBuild.
             * @return The c_str value.
             */
            "%s", currentPath.c_str());
        ImGui::OpenPopup("Browse game folder");
        openGameFolderPopup_ = false;
    }

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(),
        /**
         * @brief Handles im vec2 for this part of NeoBuild.
         * @param f The f value used by this operation.
         * @param f The f value used by this operation.
         * @return The im vec2 value.
         */
        ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(620.0f, 460.0f), ImGuiCond_Appearing);
    bool open = true;
    if (!ImGui::BeginPopupModal("Browse game folder", &open))
        return;

    ImGui::TextUnformatted("Choose a folder with TILES000.ART or a GRP archive.");
    const auto updatePath = [this]()
    {
        const std::string currentPath = dialogDirectory_.string();
        std::snprintf(gameFolderPathBuffer_.data(), gameFolderPathBuffer_.size(),
            /**
             * @brief Handles c_str for this part of NeoBuild.
             * @return The c_str value.
             */
            "%s", currentPath.c_str());
    };
    ImGui::SetNextItemWidth(-1.0f);
    if (ImGui::InputText("Folder path", gameFolderPathBuffer_.data(),
        /**
         * @brief Handles size for this part of NeoBuild.
         * @return The size value.
         */
        gameFolderPathBuffer_.size(), ImGuiInputTextFlags_EnterReturnsTrue))
    {
        const fs::path entered = fs::u8path(gameFolderPathBuffer_.data());
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
        {
            dialogDirectory_ = entered;
            /**
             * @brief Handles update path for this part of NeoBuild.
             * @return The update path value.
             */
            updatePath();
        } else
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Not a folder: " + entered.string());
    }

    if (ImGui::Button("Go"))
    {
        const fs::path entered = fs::u8path(gameFolderPathBuffer_.data());
        std::error_code pathError;
        if (fs::is_directory(entered, pathError))
        {
            dialogDirectory_ = entered;
            /**
             * @brief Handles update path for this part of NeoBuild.
             * @return The update path value.
             */
            updatePath();
        } else
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Not a folder: " + entered.string());
    }
    ImGui::SameLine();
    if (ImGui::Button("Up"))
    {
        const fs::path parent = dialogDirectory_.parent_path();
        if (!parent.empty() && parent != dialogDirectory_)
        {
            dialogDirectory_ = parent;
            /**
             * @brief Handles update path for this part of NeoBuild.
             * @return The update path value.
             */
            updatePath();
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Home"))
    {
        if (const char *home = std::getenv("HOME"))
            dialogDirectory_ = fs::u8path(home);
#if defined(_WIN32)
        /**
         * @brief Handles if for this part of NeoBuild.
         * @param profile The profile value used by this operation.
         * @return The if value.
         */
        else if (const char *profile = std::getenv("USERPROFILE"))
            dialogDirectory_ = fs::u8path(profile);
#endif
        /**
         * @brief Handles update path for this part of NeoBuild.
         * @return The update path value.
         */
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
            /**
             * @brief Handles push_back for this part of NeoBuild.
             * @return The push_back value.
             */
            directories.push_back(it->path());
    }
    std::sort(directories.begin(), directories.end());

    ImGui::BeginChild("GameFolderEntries", ImVec2(0.0f,
        /**
         * @brief Returns the current frame height with spacing.
         * @return The get frame height with spacing value.
         */
        -ImGui::GetFrameHeightWithSpacing() * 2.0f), ImGuiChildFlags_Borders);
    for (const fs::path &directory : directories)
    {
        const std::string label = "[" + directory.filename().string() + "]";
        if (ImGui::Selectable(label.c_str(), false))
        {
            dialogDirectory_ = directory;
            /**
             * @brief Handles update path for this part of NeoBuild.
             * @return The update path value.
             */
            updatePath();
        }
    }
    ImGui::EndChild();

    if (ImGui::Button("Use this folder"))
    {
        EditorDataCandidate candidate;
        std::string error;
        if (!EditorDataDiscovery::Inspect(dialogDirectory_, candidate))
            error = "No TILES000.ART or GRP archive was found in " + dialogDirectory_.string();
        /**
         * @brief Handles if for this part of NeoBuild.
         * @return The if value.
         */
        else if (!dataLoader_ || !dataLoader_(candidate, &error))
        {
            if (error.empty())
                error = "Could not load game folder " + dialogDirectory_.string();
        }

        if (error.empty())
        {
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Game folder: " + candidate.directory.string() + " (" + candidate.label + ")");
            /**
             * @brief Sets the start directory to the value supplied by the caller.
             * @param directory Folder to search or use.
             * @return The set start directory value.
             */
            SetStartDirectory(candidate.directory);
            clearTexturesNextFrame_ = true;
            open = false;
        } else
        {
            /**
             * @brief Handles post for this part of NeoBuild.
             * @param error Receives a readable explanation if the operation fails.
             * @return The post value.
             */
            Post(error);
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Cancel"))
        open = false;

    if (!open) ImGui::CloseCurrentPopup();
    ImGui::EndPopup();
}
