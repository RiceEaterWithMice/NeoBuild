/**
 * @file EditorUi.cpp
 * @brief Draws the editor windows and handles the user's map editing actions.
 */
#include "EditorUi.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <system_error>

namespace fs = std::filesystem;

static constexpr float PickRadiusPixels = 8.0f;
static constexpr int MaximumThumbnailUploadsPerFrame = 24;
static constexpr std::size_t MaximumMessages = 64;
static constexpr int TileThumbnailSize = 64;

/**
 * @brief Handles color for this part of NeoBuild.
 * @param r The r value used by this operation.
 * @param g The g value used by this operation.
 * @param b The b value used by this operation.
 * @param a The a value used by this operation.
 * @return The color value.
 */
static ImU32 Color(int r, int g, int b, int a = 255)
{
    return IM_COL32(r, g, b, a);
}

/**
 * @brief Handles flag box for this part of NeoBuild.
 * @param label The label value used by this operation.
 * @param flags The flags value used by this operation.
 * @param bit The bit value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool FlagBox(const char *label, std::uint16_t &flags, std::uint16_t bit)
{
    bool on = (flags & bit) != 0;
    if (!ImGui::Checkbox(label, &on)) return false;
    flags = static_cast<std::uint16_t>(on ? (flags | bit) : (flags & ~bit));
    return true;
}

EditorUi::EditorUi(EditorDocument &document) : doc_(document)
{
    if (ImGui::GetCurrentContext())
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    dialogDirectory_ = fs::current_path();
    /**
     * @brief Updates title using the elapsed time.
     * @return The update title value.
     */
    UpdateTitle();
}

/**
 * @brief Handles ~editor ui for this part of NeoBuild.
 * @return The ~editor ui value.
 */
EditorUi::~EditorUi()
{
    if (console_)
        for (const std::string &name : registeredConsoleCommands_)
            /**
             * @brief Handles unregister command for this part of NeoBuild.
             * @param name Name of the item to find.
             * @return The unregister command value.
             */
            console_->UnregisterCommand(name);
    /**
     * @brief Clears textures and removes its previous state.
     * @return The clear textures value.
     */
    ClearTextures();
}

void EditorUi::SetTextureCallbacks(TextureUploader upload, TextureReleaser release)
{
    /**
     * @brief Clears textures and removes its previous state.
     * @return The clear textures value.
     */
    ClearTextures();
    upload_ = std::move(upload);
    release_ = std::move(release);
}

void EditorUi::ClearTextures()
{
    if (release_)
        for (const auto &entry : thumbnails_)
            if (entry.second != 0) release_(entry.second);
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    thumbnails_.clear();
}

void EditorUi::SetStartDirectory(const fs::path &directory)
{
    std::error_code ec;
    if (fs::is_directory(directory, ec)) dialogDirectory_ = directory;
}

void EditorUi::Post(const std::string &message)
{
    /**
     * @brief Handles push_back for this part of NeoBuild.
     * @param message The message value used by this operation.
     * @return The push_back value.
     */
    messages_.push_back(message);
    if (messages_.size() > MaximumMessages) messages_.erase(messages_.begin());
    if (console_) console_->AddLog(message);
}

void EditorUi::SetTool(Tool tool)
{
    if (tool != Tool::DrawSector) draft_.clear();
    tool_ = tool;
}

void EditorUi::UpdateTitle()
{
    std::string name = doc_.GetPath().empty() ? std::string("untitled") : doc_.GetPath().filename().string();
    windowTitle_ = "Build Editor - " + name + (doc_.IsDirty() ? " *" : "");
}

// ---------------------------------------------------------------------------
// Coordinates

double EditorUi::ToMapX(float screenX, float originX, float width) const noexcept
{
    return centerX_ + (static_cast<double>(screenX) - originX - width * 0.5) / zoom_;
}

double EditorUi::ToMapY(float screenY, float originY, float height) const noexcept
{
    return centerY_ + (static_cast<double>(screenY) - originY - height * 0.5) / zoom_;
}

float EditorUi::ToScreenX(double mapX, float originX, float width) const noexcept
{
    return static_cast<float>(originX + width * 0.5 + (mapX - centerX_) * zoom_);
}

float EditorUi::ToScreenY(double mapY, float originY, float height) const noexcept
{
    return static_cast<float>(originY + height * 0.5 + (mapY - centerY_) * zoom_);
}

// ---------------------------------------------------------------------------
// File actions

void EditorUi::DoSave()
{
    if (doc_.GetPath().empty())
    {
        dialogMode_ = DialogMode::SaveAs;
        dialogName_ = "newmap.map";
        openDialogPopup_ = true;
        return;
    }
    /**
     * @brief Handles do save as for this part of NeoBuild.
     * @return The do save as value.
     */
    DoSaveAs(doc_.GetPath());
}

void EditorUi::DoSaveAs(const fs::path &path)
{
    std::string error;
    if (doc_.Save(path, &error)) Post("Saved " + path.string());
    /**
     * @brief Handles post for this part of NeoBuild.
     * @param error Receives a readable explanation if the operation fails.
     * @return The post value.
     */
    else Post("Save failed: " + error);
    /**
     * @brief Updates title using the elapsed time.
     * @return The update title value.
     */
    UpdateTitle();
}

void EditorUi::DoOpen(const fs::path &path)
{
    std::string error;
    if (doc_.Load(path, &error))
    {
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        draft_.clear();
        threeDViewInitialized_ = false;
        const BuildCamera &camera = doc_.World().camera;
        centerX_ = camera.position.x;
        centerY_ = camera.position.y;
        playerAngle_ = camera.angle;
        fitRequested_ = true;
        /**
         * @brief Handles post for this part of NeoBuild.
         * @return The post value.
         */
        Post("Opened " + path.string());
        const std::vector<std::string> problems = doc_.Validate();
        if (!problems.empty())
        {
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Map has " + std::to_string(problems.size()) + " problem(s); see Check Map");
            problems_ = problems;
            showProblems_ = true;
        }
    /**
     * @brief Handles post for this part of NeoBuild.
     * @param error Receives a readable explanation if the operation fails.
     * @return The post value.
     */
    } else Post(error);
    /**
     * @brief Updates title using the elapsed time.
     * @return The update title value.
     */
    UpdateTitle();
}

void EditorUi::RunPending(Pending action)
{
    switch (action)
    {
    case Pending::New:
        /**
         * @brief Handles new for this part of NeoBuild.
         * @return The new value.
         */
        doc_.New();
        /**
         * @brief Handles clear for this part of NeoBuild.
         * @return The clear value.
         */
        draft_.clear();
        threeDViewInitialized_ = false;
        centerX_ = centerY_ = 0.0;
        /**
         * @brief Handles post for this part of NeoBuild.
         * @return The post value.
         */
        Post("New map");
        break;
    case Pending::Open:
        dialogMode_ = DialogMode::Open;
        openDialogPopup_ = true;
        break;
    case Pending::Quit:
        quitConfirmed_ = true;
        break;
    case Pending::None:
        break;
    }
    /**
     * @brief Updates title using the elapsed time.
     * @return The update title value.
     */
    UpdateTitle();
}

void EditorUi::RequestAction(Pending action)
{
    if (doc_.IsDirty())
    {
        pending_ = action;
        openUnsavedPopup_ = true;
        return;
    }
    /**
     * @brief Handles run pending for this part of NeoBuild.
     * @param action The action value used by this operation.
     * @return The run pending value.
     */
    RunPending(action);
}

void EditorUi::RequestQuit()
{
    /**
     * @brief Handles request action for this part of NeoBuild.
     * @param Quit The quit value used by this operation.
     * @return The request action value.
     */
    RequestAction(Pending::Quit);
}

// ---------------------------------------------------------------------------
// Property edits: one undo step per drag or typed edit.

bool EditorUi::Commit(bool changed)
{
    const std::uint32_t id = ImGui::GetItemID();
    if (ImGui::IsItemDeactivated()) lastEditedItem_ = 0;
    if (!changed) return false;
    if (id != lastEditedItem_ || !ImGui::IsItemActive()) doc_.BeginEdit();
    lastEditedItem_ = id;
    return true;
}

// ---------------------------------------------------------------------------
// Frame

void EditorUi::Draw()
{
    uploadsThisFrame_ = 0;
    if (clearTexturesNextFrame_)
    {
        clearTexturesNextFrame_ = false;
        /**
         * @brief Clears textures and removes its previous state.
         * @return The clear textures value.
         */
        ClearTextures();
    }

    const ImGuiViewport *main = ImGui::GetMainViewport();
    const ImGuiID dockspaceId = ImHashStr("BuildEditorDockSpace");
    if (ImGui::DockBuilderGetNode(dockspaceId) == nullptr)
    {
        ImGui::DockBuilderAddNode(dockspaceId, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodePos(dockspaceId, main->Pos);
        ImGui::DockBuilderSetNodeSize(dockspaceId, main->Size);

        ImGuiID center = dockspaceId;
        ImGuiID left = 0;
        ImGuiID right = 0;
        ImGuiID bottom = 0;
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.23f, &right, &center);
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.22f, &left, &center);
        ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.24f, &bottom, &center);
        ImGui::DockBuilderDockWindow("Map view", center);
        ImGui::DockBuilderDockWindow("Inspector", left);
        ImGui::DockBuilderDockWindow("Tiles", right);
        ImGui::DockBuilderDockWindow("Output", bottom);
        ImGui::DockBuilderFinish(dockspaceId);
    }
    ImGui::DockSpaceOverViewport(dockspaceId, main, ImGuiDockNodeFlags_PassthruCentralNode);

    /**
     * @brief Handles the supplied shortcuts event.
     * @return The handle shortcuts value.
     */
    HandleShortcuts();
    /**
     * @brief Draws menu bar using the supplied position and size.
     * @return The draw menu bar value.
     */
    DrawMenuBar();
    /**
     * @brief Draws viewport using the supplied position and size.
     * @return The draw viewport value.
     */
    DrawViewport();
    if (showInspector_) DrawInspector();
    if (showTiles_) DrawTileBrowser();
    if (showOutput_) DrawMessages();
    /**
     * @brief Draws dialogs using the supplied position and size.
     * @return The draw dialogs value.
     */
    DrawDialogs();
    /**
     * @brief Updates title using the elapsed time.
     * @return The update title value.
     */
    UpdateTitle();
}

void EditorUi::HandleShortcuts()
{
    ImGuiIO &io = ImGui::GetIO();
    if (io.WantTextInput) return;
    const bool ctrl = io.KeyCtrl;
    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_Z, false))
    {
        const bool done = io.KeyShift ? doc_.Redo() : doc_.Undo();
        if (!done) Post(io.KeyShift ? "Nothing to redo" : "Nothing to undo");
    }
    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_Y, false) && !doc_.Redo()) Post("Nothing to redo");
    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_S, false)) DoSave();
    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_O, false)) RequestAction(Pending::Open);
    if (ctrl && ImGui::IsKeyPressed(ImGuiKey_N, false)) RequestAction(Pending::New);
    if (!ctrl)
    {
        if (ImGui::IsKeyPressed(ImGuiKey_1, false)) SetTool(Tool::Select);
        if (ImGui::IsKeyPressed(ImGuiKey_2, false)) SetTool(Tool::DrawSector);
        if (ImGui::IsKeyPressed(ImGuiKey_3, false)) SetTool(Tool::AddSprite);
        if (ImGui::IsKeyPressed(ImGuiKey_4, false)) SetTool(Tool::PlayerStart);
        if (ImGui::IsKeyPressed(ImGuiKey_5, false)) SetThreeDMode(!threeDMode_);
        if (ImGui::IsKeyPressed(ImGuiKey_G, false)) showGrid_ = !showGrid_;
        if (ImGui::IsKeyPressed(ImGuiKey_F, false)) fitRequested_ = true;
        if (ImGui::IsKeyPressed(ImGuiKey_LeftBracket, false)) grid_ = std::max(16, grid_ / 2);
        if (ImGui::IsKeyPressed(ImGuiKey_RightBracket, false)) grid_ = std::min(4096, grid_ * 2);
        if (ImGui::IsKeyPressed(ImGuiKey_Delete, false))
        {
            const EditorSelection &sel = doc_.Selection();
            if (!sel.sprites.empty())
            {
                /**
                 * @brief Starts edit.
                 * @return The begin edit value.
                 */
                doc_.BeginEdit();
                // Highest index first so earlier indices stay valid.
                /**
                 * @brief Handles indices for this part of NeoBuild.
                 * @return The indices value.
                 */
                const std::vector<std::int32_t> indices(sel.sprites.rbegin(), sel.sprites.rend());
                for (std::int32_t index : indices) doc_.DeleteSprite(index);
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (sel.sector >= 0)
            {
                /**
                 * @brief Starts edit.
                 * @return The begin edit value.
                 */
                doc_.BeginEdit();
                /**
                 * @brief Handles delete sector for this part of NeoBuild.
                 * @param sector The sector value used by this operation.
                 * @return The delete sector value.
                 */
                doc_.DeleteSector(sel.sector);
            }
        }
    }
}

void EditorUi::DrawMenuBar()
{
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu("File"))
    {
        if (ImGui::MenuItem("New", "Ctrl+N")) RequestAction(Pending::New);
        if (ImGui::MenuItem("Open...", "Ctrl+O")) RequestAction(Pending::Open);
        if (ImGui::MenuItem("Save", "Ctrl+S")) DoSave();
        if (ImGui::MenuItem("Save As..."))
        {
            dialogMode_ = DialogMode::SaveAs;
            dialogName_ = doc_.GetPath().empty() ? std::string("newmap.map") : doc_.GetPath().filename().string();
            openDialogPopup_ = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Game folder...", nullptr, false, static_cast<bool>(dataScanner_)))
            /**
             * @brief Handles prompt for data for this part of NeoBuild.
             * @return The prompt for data value.
             */
            PromptForData(dataScanner_());
        ImGui::Separator();
        if (ImGui::MenuItem("Quit")) RequestQuit();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Edit"))
    {
        if (ImGui::MenuItem("Undo", "Ctrl+Z", false, doc_.CanUndo())) doc_.Undo();
        if (ImGui::MenuItem("Redo", "Ctrl+Y", false, doc_.CanRedo())) doc_.Redo();
        ImGui::Separator();
        if (ImGui::MenuItem("Delete selection", "Del", false, !doc_.Selection().Empty()))
        {
            const EditorSelection &sel = doc_.Selection();
            if (!sel.sprites.empty())
            {
                /**
                 * @brief Starts edit.
                 * @return The begin edit value.
                 */
                doc_.BeginEdit();
                /**
                 * @brief Handles indices for this part of NeoBuild.
                 * @return The indices value.
                 */
                const std::vector<std::int32_t> indices(sel.sprites.rbegin(), sel.sprites.rend());
                for (std::int32_t index : indices) doc_.DeleteSprite(index);
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (sel.sector >= 0)
            {
                /**
                 * @brief Starts edit.
                 * @return The begin edit value.
                 */
                doc_.BeginEdit();
                /**
                 * @brief Handles delete sector for this part of NeoBuild.
                 * @param sector The sector value used by this operation.
                 * @return The delete sector value.
                 */
                doc_.DeleteSector(sel.sector);
            }
        }
        if (ImGui::MenuItem("Join coincident walls"))
        {
            /**
             * @brief Starts edit.
             * @return The begin edit value.
             */
            doc_.BeginEdit();
            const std::int32_t links = doc_.LinkCoincidentWalls();
            if (links == 0) doc_.DiscardEdit();
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post("Linked " + std::to_string(links) + " wall pair(s)");
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Tool"))
    {
        if (ImGui::MenuItem("Select / move", "1", tool_ == Tool::Select)) SetTool(Tool::Select);
        if (ImGui::MenuItem("Draw sector", "2", tool_ == Tool::DrawSector)) SetTool(Tool::DrawSector);
        if (ImGui::MenuItem("Add sprite", "3", tool_ == Tool::AddSprite)) SetTool(Tool::AddSprite);
        if (ImGui::MenuItem("Player start", "4", tool_ == Tool::PlayerStart)) SetTool(Tool::PlayerStart);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("View"))
    {
        ImGui::MenuItem("Grid", "G", &showGrid_);
        ImGui::MenuItem("Snap to grid", nullptr, &snap_);
        ImGui::MenuItem("Sprites", nullptr, &showSprites_);
        ImGui::Separator();
        if (ImGui::MenuItem("2D mode", "5", !threeDMode_)) SetThreeDMode(false);
        if (ImGui::MenuItem("3D mode", "5", threeDMode_)) SetThreeDMode(true);
        ImGui::Separator();
        ImGui::MenuItem("Inspector", nullptr, &showInspector_);
        ImGui::MenuItem("Tiles", nullptr, &showTiles_);
        ImGui::MenuItem("Output", nullptr, &showOutput_);
        ImGui::Separator();
        if (ImGui::MenuItem("Fit map to window", "F")) fitRequested_ = true;
        if (ImGui::MenuItem("Reset view"))
        {
            centerX_ = centerY_ = 0.0;
            zoom_ = 0.05;
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu("Map"))
    {
        if (ImGui::MenuItem("Check map"))
        {
            problems_ = doc_.Validate();
            showProblems_ = true;
            /**
             * @brief Handles post for this part of NeoBuild.
             * @return The post value.
             */
            Post(problems_.empty() ? std::string("Map check passed") : "Map check found " + std::to_string(problems_.size()) + " problem(s)");
        }
        ImGui::EndMenu();
    }
    ImGui::EndMainMenuBar();
}

// ---------------------------------------------------------------------------
// Viewport

void EditorUi::DrawViewport()
{
    threeDViewportBounds_ = { 0.0f, 0.0f, 0.0f, 0.0f };
    if (threeDMode_ && !threeDViewInitialized_) InitializeThreeDView();
    ImGui::SetNextWindowSize(ImVec2(1100.0f, 720.0f), ImGuiCond_FirstUseEver);
    const ImGuiWindowFlags viewportFlags = threeDMode_
        ? ImGuiWindowFlags_NoBackground : ImGuiWindowFlags_None;
    if (ImGui::Begin("Map view", nullptr, viewportFlags))
    {
        const ImU32 activeTop = IM_COL32(58, 132, 184, 255);
        const ImU32 activeBottom = IM_COL32(31, 75, 112, 255);
        const ImU32 idleTop = IM_COL32(72, 77, 87, 255);
        const ImU32 idleBottom = IM_COL32(44, 48, 56, 255);
        const ImU32 textColor = IM_COL32(245, 247, 250, 255);

        ImGui::BeginGroup();
        if (ImGui::ColoredButtonV1("2D", ImVec2(42.0f, 24.0f), textColor,
            threeDMode_ ? idleTop : activeTop, threeDMode_ ? idleBottom : activeBottom))
            /**
             * @brief Sets the three d mode to the value supplied by the caller.
             * @param false The false value used by this operation.
             * @return The set three d mode value.
             */
            SetThreeDMode(false);
        ImGui::SameLine();
        if (ImGui::ColoredButtonV1("3D", ImVec2(42.0f, 24.0f), textColor,
            threeDMode_ ? activeTop : idleTop, threeDMode_ ? activeBottom : idleBottom))
            /**
             * @brief Sets the three d mode to the value supplied by the caller.
             * @param true The true value used by this operation.
             * @return The set three d mode value.
             */
            SetThreeDMode(true);
        ImGui::SameLine();

        const struct { const char *label; Tool tool; } tools[] = {
            {"Select", Tool::Select}, {"Sector", Tool::DrawSector},
            {"Sprite", Tool::AddSprite}, {"Start", Tool::PlayerStart}
        };
        for (const auto &entry : tools)
        {
            const bool active = tool_ == entry.tool;
            if (ImGui::ColoredButtonV1(entry.label, ImVec2(62.0f, 24.0f), textColor,
                active ? activeTop : idleTop, active ? activeBottom : idleBottom))
                /**
                 * @brief Sets the tool to the value supplied by the caller.
                 * @param tool The tool value used by this operation.
                 * @return The set tool value.
                 */
                SetTool(entry.tool);
            ImGui::SameLine();
        }

        if (threeDMode_)
        {
            const char *modeLabels[] = { "Move##gizmo", "Rotate##gizmo", "Scale##gizmo" };
            for (int mode = 0; mode < 3; ++mode)
            {
                const bool active = threeDGizmoOperation_ == mode;
                if (ImGui::ColoredButtonV1(modeLabels[mode], ImVec2(64.0f, 24.0f),
                    textColor, active ? activeTop : idleTop, active ? activeBottom : idleBottom))
                    threeDGizmoOperation_ = mode;
                ImGui::SameLine();
            }

            ImGui::SetNextItemWidth(88.0f);
            ImGui::DragScalar("Near", ImGuiDataType_Double, &editorCamera3D_.nearClipPlane,
                0.01f, nullptr, nullptr, "%.3f");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(104.0f);
            ImGui::DragScalar("Far", ImGuiDataType_Double, &editorCamera3D_.farClipPlane,
                16.0f, nullptr, nullptr, "%.1f");
            editorCamera3D_.nearClipPlane =
                std::clamp(editorCamera3D_.nearClipPlane, 0.001, 1000.0);
            editorCamera3D_.farClipPlane = std::clamp(editorCamera3D_.farClipPlane,
                editorCamera3D_.nearClipPlane + 1.0, 10000000.0);
        } else
        {
            ImGui::Checkbox("Snap", &snap_);
            ImGui::SameLine();
        }

        ImGui::SetNextItemWidth(90.0f);
        ImGui::InputInt("Grid", &grid_, 0, 0);
        grid_ = std::clamp(grid_, 1, 8192);
        ImGui::EndGroup();
        ImGui::Separator();

        const ImVec2 origin = ImGui::GetCursorScreenPos();
        ImVec2 size = ImGui::GetContentRegionAvail();
        size.x = std::max(size.x, 16.0f);
        size.y = std::max(size.y, 16.0f);
        threeDViewportBounds_ = { origin.x, origin.y, size.x, size.y };

        if (!threeDMode_ && fitRequested_)
        {
            fitRequested_ = false;
            const BuildWorld &world = doc_.World();
            if (!world.walls.empty())
            {
                double minX = world.walls[0].x, maxX = minX, minY = world.walls[0].y, maxY = minY;
                for (const BuildWall &wall : world.walls)
                {
                    minX = std::min<double>(minX, wall.x);
                    maxX = std::max<double>(maxX, wall.x);
                    minY = std::min<double>(minY, wall.y);
                    maxY = std::max<double>(maxY, wall.y);
                }
                centerX_ = (minX + maxX) * 0.5;
                centerY_ = (minY + maxY) * 0.5;
                const double spanX = std::max(maxX - minX, 1024.0);
                const double spanY = std::max(maxY - minY, 1024.0);
                zoom_ = std::clamp(std::min(static_cast<double>(size.x) / spanX,
                    static_cast<double>(size.y) / spanY) * 0.9, 0.002, 2.0);
            }
        }

        ImGui::Dummy(size);
        const bool hovered = ImGui::IsItemHovered();
        ImDrawList *drawList = ImGui::GetWindowDrawList();
        /**
         * @brief Handles push clip rect for this part of NeoBuild.
         * @param origin The origin value used by this operation.
         * @param true The true value used by this operation.
         * @return The push clip rect value.
         */
        drawList->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), true);
        if (threeDMode_)
        {
            /**
             * @brief Draws three d grid using the supplied position and size.
             * @param drawList The draw list value used by this operation.
             * @param origin The origin value used by this operation.
             * @param size The size value used by this operation.
             * @return The draw three d grid value.
             */
            DrawThreeDGrid(drawList, origin, size);
            /**
             * @brief Handles the supplied three d viewport input event.
             * @param origin The origin value used by this operation.
             * @param size The size value used by this operation.
             * @param hovered The hovered value used by this operation.
             * @return The handle three d viewport input value.
             */
            HandleThreeDViewportInput(origin, size, hovered);
        } else
        {
            /**
             * @brief Handles the supplied viewport input event.
             * @param origin The origin value used by this operation.
             * @param size The size value used by this operation.
             * @param hovered The hovered value used by this operation.
             * @return The handle viewport input value.
             */
            HandleViewportInput(origin, size, hovered);
            /**
             * @brief Draws grid and geometry using the supplied position and size.
             * @param drawList The draw list value used by this operation.
             * @param origin The origin value used by this operation.
             * @param size The size value used by this operation.
             * @return The draw grid and geometry value.
             */
            DrawGridAndGeometry(drawList, origin, size);
        }
        /**
         * @brief Handles pop clip rect for this part of NeoBuild.
         * @return The pop clip rect value.
         */
        drawList->PopClipRect();

        char status[280];
        if (threeDMode_)
        {
            std::snprintf(status, sizeof status,
                "3D  x %d  y %d  z %d  angle %d  | free camera  | clip %.3f..%.1f  | WASD fly, right-drag look, Q/E height",
                static_cast<int>(std::lround(editorCamera3D_.position.x)),
                static_cast<int>(std::lround(editorCamera3D_.position.y)),
                static_cast<int>(std::lround(editorCamera3D_.position.z)),
                editorCamera3D_.angle,
                editorCamera3D_.nearClipPlane, editorCamera3D_.farClipPlane);
            /**
             * @brief Handles add text for this part of NeoBuild.
             * @param status The status value used by this operation.
             * @return The add text value.
             */
            drawList->AddText(ImVec2(origin.x + 8.0f,
                origin.y + size.y - ImGui::GetTextLineHeight() - 6.0f),
                /**
                 * @brief Handles color for this part of NeoBuild.
                 * @return The color value.
                 */
                Color(210, 215, 225), status);
            if (tool_ == Tool::DrawSector)
                /**
                 * @brief Handles add text for this part of NeoBuild.
                 * @return The add text value.
                 */
                drawList->AddText(ImVec2(origin.x + 8.0f,
                    origin.y + size.y - 2.0f * ImGui::GetTextLineHeight() - 8.0f),
                    /**
                     * @brief Handles color for this part of NeoBuild.
                     * @return The color value.
                     */
                    Color(255, 220, 120), "Sector drawing is available in 2D mode");
        } else
        {
            const ImVec2 mouse = ImGui::GetIO().MousePos;
            const double mx = ToMapX(mouse.x, origin.x, size.x);
            const double my = ToMapY(mouse.y, origin.y, size.y);
            std::snprintf(status, sizeof status,
                "2D  x %d  y %d  zoom %.3f  sectors %zu  walls %zu  sprites %zu",
                static_cast<int>(std::lround(mx)), static_cast<int>(std::lround(my)), zoom_,
                /**
                 * @brief Handles world for this part of NeoBuild.
                 * @return The world value.
                 */
                doc_.World().sectors.size(), doc_.World().walls.size(), doc_.World().sprites.size());
            /**
             * @brief Handles add text for this part of NeoBuild.
             * @param status The status value used by this operation.
             * @return The add text value.
             */
            drawList->AddText(ImVec2(origin.x + 8.0f,
                origin.y + size.y - ImGui::GetTextLineHeight() - 6.0f),
                /**
                 * @brief Handles color for this part of NeoBuild.
                 * @return The color value.
                 */
                Color(200, 200, 200), status);
            if (tool_ == Tool::DrawSector)
                /**
                 * @brief Handles add text for this part of NeoBuild.
                 * @param points The points value used by this operation.
                 * @param close The close value used by this operation.
                 * @return The add text value.
                 */
                drawList->AddText(ImVec2(origin.x + 8.0f,
                    origin.y + size.y - 2.0f * ImGui::GetTextLineHeight() - 8.0f),
                    /**
                     * @brief Handles color for this part of NeoBuild.
                     * @return The color value.
                     */
                    Color(255, 220, 120),
                    "Click to add points, click the first point or press Enter to close, Esc/right-click to cancel");
        }
    }
    ImGui::End();
}

void EditorUi::FinishSectorDraft()
{
    if (draft_.size() < 3)
    {
        /**
         * @brief Handles post for this part of NeoBuild.
         * @return The post value.
         */
        Post("A sector needs at least three points");
        return;
    }
    std::string error;
    /**
     * @brief Starts edit.
     * @return The begin edit value.
     */
    doc_.BeginEdit();
    const std::int32_t sector = doc_.AddSector(draft_, newCeilingZ_, newFloorZ_,
                                               static_cast<std::int16_t>(currentTile_),
                                               static_cast<std::int16_t>(currentTile_),
                                               static_cast<std::int16_t>(currentTile_), &error);
    if (sector < 0)
    {
        /**
         * @brief Handles discard edit for this part of NeoBuild.
         * @return The discard edit value.
         */
        doc_.DiscardEdit();
        /**
         * @brief Handles post for this part of NeoBuild.
         * @param error Receives a readable explanation if the operation fails.
         * @return The post value.
         */
        Post("Cannot create sector: " + error);
        return;
    }
    /**
     * @brief Handles clear for this part of NeoBuild.
     * @return The clear value.
     */
    draft_.clear();
    /**
     * @brief Handles post for this part of NeoBuild.
     * @return The post value.
     */
    Post("Created sector " + std::to_string(sector));
}

void EditorUi::HandleViewportInput(ImVec2 origin, ImVec2 size, bool hovered)
{
    ImGuiIO &io = ImGui::GetIO();
    const double mapX = ToMapX(io.MousePos.x, origin.x, size.x);
    const double mapY = ToMapY(io.MousePos.y, origin.y, size.y);
    const std::int32_t snapX = EditorDocument::Snap(static_cast<std::int32_t>(std::lround(mapX)), snap_ ? grid_ : 1);
    const std::int32_t snapY = EditorDocument::Snap(static_cast<std::int32_t>(std::lround(mapY)), snap_ ? grid_ : 1);
    const double pickRadius = static_cast<double>(PickRadiusPixels) / zoom_;

    if (hovered && io.MouseWheel != 0.0f)
    {
        const double factor = std::pow(1.15, static_cast<double>(io.MouseWheel));
        const double newZoom = std::clamp(zoom_ * factor, 0.002, 2.0);
        // Keep the point under the cursor fixed.
        centerX_ = mapX - (mapX - centerX_) * zoom_ / newZoom;
        centerY_ = mapY - (mapY - centerY_) * zoom_ / newZoom;
        zoom_ = newZoom;
    }
    if (hovered && (ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0f) ||
                    (ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f) && tool_ != Tool::DrawSector)))
    {
        centerX_ -= static_cast<double>(io.MouseDelta.x) / zoom_;
        centerY_ -= static_cast<double>(io.MouseDelta.y) / zoom_;
    }

    EditorSelection &sel = doc_.Selection();
    const bool leftClicked = hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left);

    switch (tool_)
    {
    case Tool::Select:
        if (leftClicked)
        {
            std::int32_t vertex = doc_.PickVertex(mapX, mapY, pickRadius);
            const std::int32_t sprite = vertex < 0 && showSprites_ ? doc_.PickSprite(mapX, mapY, pickRadius) : -1;
            if (!io.KeyShift) sel.Clear();
            if (vertex >= 0)
            {
                /**
                 * @brief Handles insert for this part of NeoBuild.
                 * @param vertex The vertex value used by this operation.
                 * @return The insert value.
                 */
                sel.vertices.insert(vertex);
                sel.sector = doc_.SectorOfWall(vertex);
                dragVertex_ = vertex;
                dragging_ = true;
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (sprite >= 0)
            {
                /**
                 * @brief Handles insert for this part of NeoBuild.
                 * @param sprite The sprite value used by this operation.
                 * @return The insert value.
                 */
                sel.sprites.insert(sprite);
                dragSprite_ = sprite;
                dragging_ = true;
            } else
            {
                const std::int32_t wall = doc_.PickWall(mapX, mapY, pickRadius);
                if (wall >= 0 && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    /**
                     * @brief Starts edit.
                     * @return The begin edit value.
                     */
                    doc_.BeginEdit();
                    if (doc_.SplitWall(wall, snapX, snapY) < 0) doc_.DiscardEdit();
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
                } else if (wall >= 0)
                {
                    sel.wall = wall;
                    sel.sector = doc_.SectorOfWall(wall);
                } else
                {
                    sel.sector = doc_.PickSector(mapX, mapY);
                }
            }
            dragEditStarted_ = false;
            dragStartX_ = mapX;
            dragStartY_ = mapY;
        }
        if (dragging_)
        {
            if (!ImGui::IsMouseDown(ImGuiMouseButton_Left))
            {
                dragging_ = false;
                dragVertex_ = dragSprite_ = -1;
                dragEditStarted_ = false;
                if (doc_.IsDirty())
                {
                    const std::vector<std::string> problems = doc_.Validate();
                    if (!problems.empty()) Post("Warning: " + problems.front());
                }
            /**
             * @brief Handles if for this part of NeoBuild.
             * @return The if value.
             */
            } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f))
            {
                if (dragVertex_ >= 0)
                {
                    const BuildWall &w = doc_.World().walls[static_cast<std::size_t>(dragVertex_)];
                    if (w.x != snapX || w.y != snapY)
                    {
                        if (!dragEditStarted_) { doc_.BeginEdit(); dragEditStarted_ = true; }
                        /**
                         * @brief Handles move vertex for this part of NeoBuild.
                         * @param dragVertex_ The drag vertex_ value used by this operation.
                         * @param snapX The snap x value used by this operation.
                         * @param snapY The snap y value used by this operation.
                         * @return The move vertex value.
                         */
                        doc_.MoveVertex(dragVertex_, snapX, snapY);
                    }
                /**
                 * @brief Handles if for this part of NeoBuild.
                 * @return The if value.
                 */
                } else if (dragSprite_ >= 0)
                {
                    const BuildSprite &s = doc_.World().sprites[static_cast<std::size_t>(dragSprite_)];
                    if (static_cast<std::int32_t>(s.position.x) != snapX || static_cast<std::int32_t>(s.position.y) != snapY)
                    {
                        if (!dragEditStarted_) { doc_.BeginEdit(); dragEditStarted_ = true; }
                        /**
                         * @brief Handles move sprite for this part of NeoBuild.
                         * @param dragSprite_ The drag sprite_ value used by this operation.
                         * @param snapX The snap x value used by this operation.
                         * @param snapY The snap y value used by this operation.
                         * @return The move sprite value.
                         */
                        doc_.MoveSprite(dragSprite_, snapX, snapY);
                    }
                }
            }
        }
        break;

    case Tool::DrawSector:
        if (leftClicked)
        {
            if (draft_.size() >= 3 && std::hypot(static_cast<double>(draft_.front().x) - mapX,
                                                 static_cast<double>(draft_.front().y) - mapY) <= pickRadius)
                /**
                 * @brief Handles finish sector draft for this part of NeoBuild.
                 * @return The finish sector draft value.
                 */
                FinishSectorDraft();
            else
            {
                // Join an existing vertex when the cursor is on one.
                const std::int32_t vertex = doc_.PickVertex(mapX, mapY, pickRadius);
                EditorPoint point{snapX, snapY};
                if (vertex >= 0)
                {
                    point.x = doc_.World().walls[static_cast<std::size_t>(vertex)].x;
                    point.y = doc_.World().walls[static_cast<std::size_t>(vertex)].y;
                }
                /**
                 * @brief Handles push_back for this part of NeoBuild.
                 * @param point The point value used by this operation.
                 * @return The push_back value.
                 */
                draft_.push_back(point);
            }
        }
        if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) draft_.clear();
        if (!io.WantTextInput)
        {
            if (ImGui::IsKeyPressed(ImGuiKey_Enter, false)) FinishSectorDraft();
            if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) draft_.clear();
            if (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) && !draft_.empty()) draft_.pop_back();
        }
        break;

    case Tool::AddSprite:
        if (leftClicked)
        {
            /**
             * @brief Starts edit.
             * @return The begin edit value.
             */
            doc_.BeginEdit();
            if (doc_.AddSprite(snapX, snapY, static_cast<std::int16_t>(currentTile_)) < 0)
            {
                /**
                 * @brief Handles discard edit for this part of NeoBuild.
                 * @return The discard edit value.
                 */
                doc_.DiscardEdit();
                /**
                 * @brief Handles post for this part of NeoBuild.
                 * @return The post value.
                 */
                Post("Sprites must be placed inside a sector");
            }
        }
        break;

    case Tool::PlayerStart:
        if (leftClicked)
        {
            /**
             * @brief Starts edit.
             * @return The begin edit value.
             */
            doc_.BeginEdit();
            /**
             * @brief Sets the player start to the value supplied by the caller.
             * @param snapX The snap x value used by this operation.
             * @param snapY The snap y value used by this operation.
             * @param playerAngle_ The player angle_ value used by this operation.
             * @return The set player start value.
             */
            doc_.SetPlayerStart(snapX, snapY, playerAngle_);
            if (doc_.World().camera.sector < 0) Post("The player start is outside every sector");
        }
        break;
    }
}

void EditorUi::DrawGridAndGeometry(ImDrawList *drawList, ImVec2 origin, ImVec2 size)
{
    const BuildWorld &world = doc_.World();
    const EditorSelection &sel = doc_.Selection();

    /**
     * @brief Handles add rect filled for this part of NeoBuild.
     * @param origin The origin value used by this operation.
     * @return The add rect filled value.
     */
    drawList->AddRectFilled(origin, ImVec2(origin.x + size.x, origin.y + size.y), Color(24, 26, 30));

    if (showGrid_)
    {
        // Skip lines when they would be denser than 8 pixels.
        double step = grid_;
        while (step * zoom_ < 8.0) step *= 2.0;
        const double left = ToMapX(origin.x, origin.x, size.x);
        const double right = ToMapX(origin.x + size.x, origin.x, size.x);
        const double top = ToMapY(origin.y, origin.y, size.y);
        const double bottom = ToMapY(origin.y + size.y, origin.y, size.y);
        for (double x = std::floor(left / step) * step; x <= right; x += step)
        {
            const float sx = ToScreenX(x, origin.x, size.x);
            const bool major = std::fmod(std::fabs(x), step * 8.0) < 0.5;
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @return The add line value.
             */
            drawList->AddLine(ImVec2(sx, origin.y), ImVec2(sx, origin.y + size.y), major ? Color(60, 64, 72) : Color(38, 41, 47));
        }
        for (double y = std::floor(top / step) * step; y <= bottom; y += step)
        {
            const float sy = ToScreenY(y, origin.y, size.y);
            const bool major = std::fmod(std::fabs(y), step * 8.0) < 0.5;
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @return The add line value.
             */
            drawList->AddLine(ImVec2(origin.x, sy), ImVec2(origin.x + size.x, sy), major ? Color(60, 64, 72) : Color(38, 41, 47));
        }
        const float ax = ToScreenX(0.0, origin.x, size.x);
        const float ay = ToScreenY(0.0, origin.y, size.y);
        /**
         * @brief Handles add line for this part of NeoBuild.
         * @return The add line value.
         */
        drawList->AddLine(ImVec2(ax, origin.y), ImVec2(ax, origin.y + size.y), Color(90, 50, 50));
        /**
         * @brief Handles add line for this part of NeoBuild.
         * @return The add line value.
         */
        drawList->AddLine(ImVec2(origin.x, ay), ImVec2(origin.x + size.x, ay), Color(50, 90, 50));
    }

    const auto screen = [&](const BuildWall &w)
    {
        return ImVec2(ToScreenX(w.x, origin.x, size.x), ToScreenY(w.y, origin.y, size.y));
    };

    for (std::size_t s = 0; s < world.sectors.size(); ++s)
    {
        const BuildSector &sector = world.sectors[s];
        const bool selectedSector = sel.sector == static_cast<std::int32_t>(s);
        for (std::uint32_t i = 0; i < sector.wallCount; ++i)
        {
            const std::size_t index = sector.firstWall + i;
            if (index >= world.walls.size()) break;
            const BuildWall &wall = world.walls[index];
            if (wall.point2 >= world.walls.size()) continue;
            const BuildWall &next = world.walls[wall.point2];
            ImU32 color = wall.nextWall >= 0 ? Color(200, 90, 90) : Color(220, 220, 225);
            float thickness = 1.0f;
            if (selectedSector) { color = wall.nextWall >= 0 ? Color(255, 140, 90) : Color(255, 215, 90); thickness = 1.5f; }
            if (sel.wall == static_cast<std::int32_t>(index)) { color = Color(90, 220, 255); thickness = 3.0f; }
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @param color The color value used by this operation.
             * @param thickness The thickness value used by this operation.
             * @return The add line value.
             */
            drawList->AddLine(screen(wall), screen(next), color, thickness);
        }
    }

    for (std::size_t i = 0; i < world.walls.size(); ++i)
    {
        const ImVec2 p = screen(world.walls[i]);
        const bool selected = sel.vertices.count(static_cast<std::int32_t>(i)) != 0;
        const float r = selected ? 4.0f : 2.5f;
        /**
         * @brief Handles add rect filled for this part of NeoBuild.
         * @return The add rect filled value.
         */
        drawList->AddRectFilled(ImVec2(p.x - r, p.y - r), ImVec2(p.x + r, p.y + r), selected ? Color(90, 220, 255) : Color(150, 150, 160));
    }

    if (showSprites_)
    {
        for (std::size_t i = 0; i < world.sprites.size(); ++i)
        {
            const BuildSprite &sprite = world.sprites[i];
            /**
             * @brief Handles p for this part of NeoBuild.
             * @return The p value.
             */
            const ImVec2 p(ToScreenX(sprite.position.x, origin.x, size.x), ToScreenY(sprite.position.y, origin.y, size.y));
            const bool selected = sel.sprites.count(static_cast<std::int32_t>(i)) != 0;
            /**
             * @brief Handles add circle filled for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @param f The f value used by this operation.
             * @return The add circle filled value.
             */
            drawList->AddCircleFilled(p, selected ? 5.0f : 3.5f, selected ? Color(90, 220, 255) : Color(110, 190, 110));
            const double radians = static_cast<double>(sprite.angle & 2047) * 3.14159265358979323846 / 1024.0;
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @param p The p value used by this operation.
             * @return The add line value.
             */
            drawList->AddLine(p, ImVec2(p.x + static_cast<float>(std::cos(radians)) * 12.0f, p.y + static_cast<float>(std::sin(radians)) * 12.0f),
                              /**
                               * @brief Handles color for this part of NeoBuild.
                               * @return The color value.
                               */
                              Color(110, 190, 110));
        }
    }

    // Player start.
    {
        const BuildCamera &camera = world.camera;
        /**
         * @brief Handles p for this part of NeoBuild.
         * @return The p value.
         */
        const ImVec2 p(ToScreenX(camera.position.x, origin.x, size.x), ToScreenY(camera.position.y, origin.y, size.y));
        const double radians = static_cast<double>(camera.angle & 2047) * 3.14159265358979323846 / 1024.0;
        const float dx = static_cast<float>(std::cos(radians));
        const float dy = static_cast<float>(std::sin(radians));
        /**
         * @brief Handles add triangle filled for this part of NeoBuild.
         * @return The add triangle filled value.
         */
        drawList->AddTriangleFilled(ImVec2(p.x + dx * 12.0f, p.y + dy * 12.0f),
                                    /**
                                     * @brief Handles im vec2 for this part of NeoBuild.
                                     * @param f The f value used by this operation.
                                     * @param f The f value used by this operation.
                                     * @return The im vec2 value.
                                     */
                                    ImVec2(p.x - dx * 6.0f - dy * 6.0f, p.y - dy * 6.0f + dx * 6.0f),
                                    /**
                                     * @brief Handles im vec2 for this part of NeoBuild.
                                     * @param f The f value used by this operation.
                                     * @param f The f value used by this operation.
                                     * @return The im vec2 value.
                                     */
                                    ImVec2(p.x - dx * 6.0f + dy * 6.0f, p.y - dy * 6.0f - dx * 6.0f),
                                    camera.sector >= 0 ? Color(255, 240, 120) : Color(255, 80, 80));
    }

    // Sector being drawn.
    if (tool_ == Tool::DrawSector && !draft_.empty())
    {
        for (std::size_t i = 0; i + 1 < draft_.size(); ++i)
            /**
             * @brief Handles add line for this part of NeoBuild.
             * @param f The f value used by this operation.
             * @return The add line value.
             */
            drawList->AddLine(ImVec2(ToScreenX(draft_[i].x, origin.x, size.x), ToScreenY(draft_[i].y, origin.y, size.y)),
                              /**
                               * @brief Handles im vec2 for this part of NeoBuild.
                               * @return The im vec2 value.
                               */
                              ImVec2(ToScreenX(draft_[i + 1].x, origin.x, size.x), ToScreenY(draft_[i + 1].y, origin.y, size.y)),
                              /**
                               * @brief Handles color for this part of NeoBuild.
                               * @return The color value.
                               */
                              Color(120, 255, 160), 2.0f);
        /**
         * @brief Handles last for this part of NeoBuild.
         * @return The last value.
         */
        const ImVec2 last(ToScreenX(draft_.back().x, origin.x, size.x), ToScreenY(draft_.back().y, origin.y, size.y));
        /**
         * @brief Handles add line for this part of NeoBuild.
         * @param last The last value used by this operation.
         * @param MousePos The mouse pos value used by this operation.
         * @return The add line value.
         */
        drawList->AddLine(last, ImGui::GetIO().MousePos, Color(120, 255, 160, 120));
        for (const EditorPoint &p : draft_)
            /**
             * @brief Handles add circle filled for this part of NeoBuild.
             * @param f The f value used by this operation.
             * @return The add circle filled value.
             */
            drawList->AddCircleFilled(ImVec2(ToScreenX(p.x, origin.x, size.x), ToScreenY(p.y, origin.y, size.y)), 3.5f, Color(120, 255, 160));
    }
}

// ---------------------------------------------------------------------------
// Inspector

void EditorUi::DrawInspector()
{
    ImGui::SetNextWindowSize(ImVec2(320.0f, 520.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Inspector", &showInspector_))
    {
        const EditorSelection &sel = doc_.Selection();
        if (ImGui::CollapsingHeader("Defaults", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::InputInt("Ceiling Z", &newCeilingZ_, 256, 4096);
            ImGui::InputInt("Floor Z", &newFloorZ_, 256, 4096);
            ImGui::InputInt("Tile", &currentTile_, 1, 16);
            currentTile_ = std::clamp(currentTile_, 0, static_cast<int>(BuildMaxTiles) - 1);
            ImGui::SliderInt("Start angle", &playerAngle_, 0, 2047);
        }
        if (sel.sector >= 0 && static_cast<std::size_t>(sel.sector) < doc_.World().sectors.size())
            if (ImGui::CollapsingHeader("Sector", ImGuiTreeNodeFlags_DefaultOpen)) SectorInspector();
        if (sel.wall >= 0 && static_cast<std::size_t>(sel.wall) < doc_.World().walls.size())
            if (ImGui::CollapsingHeader("Wall", ImGuiTreeNodeFlags_DefaultOpen)) WallInspector();
        if (!sel.sprites.empty() && static_cast<std::size_t>(*sel.sprites.begin()) < doc_.World().sprites.size())
            if (ImGui::CollapsingHeader("Sprite", ImGuiTreeNodeFlags_DefaultOpen)) SpriteInspector();
        if (ImGui::CollapsingHeader("Player start")) CameraInspector();
    }
    ImGui::End();
}

void EditorUi::SectorInspector()
{
    BuildSector &s = doc_.World().sectors[static_cast<std::size_t>(doc_.Selection().sector)];
    ImGui::Text("Sector %d, %u walls", doc_.Selection().sector, s.wallCount);

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
        }
    };

    {
        int ceiling = s.ceilingZ;
        const bool changed = ImGui::DragInt("Ceiling Z", &ceiling, 16.0f, -(1 << 22), 1 << 22);
        if (Commit(changed)) { s.ceilingZ = ceiling; doc_.MarkModified(); }
        int floor = s.floorZ;
        const bool floorChanged = ImGui::DragInt("Floor Z", &floor, 16.0f, -(1 << 22), 1 << 22);
        if (Commit(floorChanged)) { s.floorZ = floor; doc_.MarkModified(); }
        if (s.ceilingZ > s.floorZ) ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "Ceiling is below the floor");
    }

    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param ceilingTexture The ceiling texture value used by this operation.
     * @return The int field value.
     */
    intField("Ceiling tile", s.ceilingTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##ceiling")) { doc_.BeginEdit(); s.ceilingTexture = static_cast<std::int16_t>(currentTile_); }
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param floorTexture The floor texture value used by this operation.
     * @return The int field value.
     */
    intField("Floor tile", s.floorTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##floor")) { doc_.BeginEdit(); s.floorTexture = static_cast<std::int16_t>(currentTile_); }
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param ceilingShade The ceiling shade value used by this operation.
     * @return The int field value.
     */
    intField("Ceiling shade", s.ceilingShade, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param floorShade The floor shade value used by this operation.
     * @return The int field value.
     */
    intField("Floor shade", s.floorShade, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param ceilingPalette The ceiling palette value used by this operation.
     * @return The int field value.
     */
    intField("Ceiling palette", s.ceilingPalette, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param floorPalette The floor palette value used by this operation.
     * @return The int field value.
     */
    intField("Floor palette", s.floorPalette, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param ceilingSlope The ceiling slope value used by this operation.
     * @return The int field value.
     */
    intField("Ceiling slope", s.ceilingSlope, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param floorSlope The floor slope value used by this operation.
     * @return The int field value.
     */
    intField("Floor slope", s.floorSlope, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param visibility The visibility value used by this operation.
     * @return The int field value.
     */
    intField("Visibility", s.visibility, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param lotag The lotag value used by this operation.
     * @return The int field value.
     */
    intField("Lotag", s.lotag, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param hitag The hitag value used by this operation.
     * @return The int field value.
     */
    intField("Hitag", s.hitag, -32768, 32767);

    if (ImGui::TreeNode("Ceiling flags"))
    {
        std::uint16_t f = s.ceilingFlags;
        bool changed = false;
        changed |= Commit(FlagBox("Parallax", f, 1));
        changed |= Commit(FlagBox("Sloped", f, 2));
        changed |= Commit(FlagBox("Swap XY", f, 4));
        changed |= Commit(FlagBox("Expand", f, 8));
        changed |= Commit(FlagBox("Flip X", f, 16));
        changed |= Commit(FlagBox("Flip Y", f, 32));
        if (changed) { s.ceilingFlags = f; doc_.MarkModified(); }
        ImGui::TreePop();
    }
    if (ImGui::TreeNode("Floor flags"))
    {
        std::uint16_t f = s.floorFlags;
        bool changed = false;
        changed |= Commit(FlagBox("Parallax", f, 1));
        changed |= Commit(FlagBox("Sloped", f, 2));
        changed |= Commit(FlagBox("Swap XY", f, 4));
        changed |= Commit(FlagBox("Expand", f, 8));
        changed |= Commit(FlagBox("Flip X", f, 16));
        changed |= Commit(FlagBox("Flip Y", f, 32));
        if (changed) { s.floorFlags = f; doc_.MarkModified(); }
        ImGui::TreePop();
    }
}

void EditorUi::WallInspector()
{
    BuildWall &w = doc_.World().walls[static_cast<std::size_t>(doc_.Selection().wall)];
    ImGui::Text("Wall %d%s", doc_.Selection().wall, w.nextWall >= 0 ? " (portal)" : "");
    int x = w.x;
    int y = w.y;
    bool moved = false;
    moved |= ImGui::DragInt("X", &x, 16.0f);
    moved |= ImGui::DragInt("Y", &y, 16.0f);
    if (Commit(moved))
    {
        if (doc_.MoveVertex(doc_.Selection().wall, x, y))
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
        else
            /**
             * @brief Handles discard edit for this part of NeoBuild.
             * @return The discard edit value.
             */
            doc_.DiscardEdit();
    }

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
        }
    };

    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param texture The texture value used by this operation.
     * @return The int field value.
     */
    intField("Tile", w.texture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##wall")) { doc_.BeginEdit(); w.texture = static_cast<std::int16_t>(currentTile_); }
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param overTexture The over texture value used by this operation.
     * @return The int field value.
     */
    intField("Over tile", w.overTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param shade The shade value used by this operation.
     * @return The int field value.
     */
    intField("Shade", w.shade, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param palette The palette value used by this operation.
     * @return The int field value.
     */
    intField("Palette", w.palette, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param xRepeat The x repeat value used by this operation.
     * @return The int field value.
     */
    intField("X repeat", w.xRepeat, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param yRepeat The y repeat value used by this operation.
     * @return The int field value.
     */
    intField("Y repeat", w.yRepeat, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param xPan The x pan value used by this operation.
     * @return The int field value.
     */
    intField("X pan", w.xPan, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param yPan The y pan value used by this operation.
     * @return The int field value.
     */
    intField("Y pan", w.yPan, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param lotag The lotag value used by this operation.
     * @return The int field value.
     */
    intField("Lotag", w.lotag, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param hitag The hitag value used by this operation.
     * @return The int field value.
     */
    intField("Hitag", w.hitag, -32768, 32767);

    if (ImGui::TreeNode("Wall flags"))
    {
        std::uint16_t f = w.flags;
        bool changed = false;
        changed |= Commit(FlagBox("Blocking", f, 1));
        changed |= Commit(FlagBox("Swap bottom tiles", f, 2));
        changed |= Commit(FlagBox("Align to bottom", f, 4));
        changed |= Commit(FlagBox("Flip X", f, 8));
        changed |= Commit(FlagBox("Masking", f, 16));
        changed |= Commit(FlagBox("One-way", f, 32));
        changed |= Commit(FlagBox("Blocks hitscan", f, 64));
        changed |= Commit(FlagBox("Translucent", f, 128));
        changed |= Commit(FlagBox("Flip Y", f, 256));
        changed |= Commit(FlagBox("Translucent reversed", f, 512));
        if (changed) { w.flags = f; doc_.MarkModified(); }
        ImGui::TreePop();
    }
}

void EditorUi::SpriteInspector()
{
    const std::int32_t index = *doc_.Selection().sprites.begin();
    BuildSprite &s = doc_.World().sprites[static_cast<std::size_t>(index)];
    ImGui::Text("Sprite %d in sector %d (%d selected)", index, s.sector, static_cast<int>(doc_.Selection().sprites.size()));

    int x = static_cast<int>(std::lround(s.position.x));
    int y = static_cast<int>(std::lround(s.position.y));
    bool moved = false;
    moved |= ImGui::DragInt("X", &x, 16.0f);
    moved |= ImGui::DragInt("Y", &y, 16.0f);
    if (Commit(moved))
    {
        if (doc_.MoveSprite(index, x, y))
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
        else
            /**
             * @brief Handles discard edit for this part of NeoBuild.
             * @return The discard edit value.
             */
            doc_.DiscardEdit();
    }

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
            /**
             * @brief Handles mark modified for this part of NeoBuild.
             * @return The mark modified value.
             */
            doc_.MarkModified();
        }
    };

    {
        int z = static_cast<int>(s.position.z);
        const bool changed = ImGui::DragInt("Z", &z, 16.0f, -(1 << 22), 1 << 22);
        if (Commit(changed)) { s.position.z = z; doc_.MarkModified(); }
    }
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param texture The texture value used by this operation.
     * @return The int field value.
     */
    intField("Tile", s.texture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##sprite")) { doc_.BeginEdit(); s.texture = static_cast<std::int16_t>(currentTile_); }
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param angle The angle value used by this operation.
     * @return The int field value.
     */
    intField("Angle", s.angle, 0, 2047);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param shade The shade value used by this operation.
     * @return The int field value.
     */
    intField("Shade", s.shade, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param palette The palette value used by this operation.
     * @return The int field value.
     */
    intField("Palette", s.palette, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param xRepeat The x repeat value used by this operation.
     * @return The int field value.
     */
    intField("X repeat", s.xRepeat, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param yRepeat The y repeat value used by this operation.
     * @return The int field value.
     */
    intField("Y repeat", s.yRepeat, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param xOffset The x offset value used by this operation.
     * @return The int field value.
     */
    intField("X offset", s.xOffset, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param yOffset The y offset value used by this operation.
     * @return The int field value.
     */
    intField("Y offset", s.yOffset, -128, 127);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param clipDistance The clip distance value used by this operation.
     * @return The int field value.
     */
    intField("Clip distance", s.clipDistance, 0, 255);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param lotag The lotag value used by this operation.
     * @return The int field value.
     */
    intField("Lotag", s.lotag, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param hitag The hitag value used by this operation.
     * @return The int field value.
     */
    intField("Hitag", s.hitag, -32768, 32767);
    /**
     * @brief Handles int field for this part of NeoBuild.
     * @param extra The extra value used by this operation.
     * @return The int field value.
     */
    intField("Extra", s.extra, -32768, 32767);

    if (ImGui::TreeNode("Sprite flags"))
    {
        std::uint16_t f = s.flags;
        bool changed = false;
        changed |= Commit(FlagBox("Blocking", f, 1));
        changed |= Commit(FlagBox("Translucent", f, 2));
        changed |= Commit(FlagBox("Flip X", f, 4));
        changed |= Commit(FlagBox("Flip Y", f, 8));
        changed |= Commit(FlagBox("Wall aligned", f, 16));
        changed |= Commit(FlagBox("Floor aligned", f, 32));
        changed |= Commit(FlagBox("One-sided", f, 64));
        changed |= Commit(FlagBox("Centered", f, 128));
        changed |= Commit(FlagBox("Blocks hitscan", f, 256));
        changed |= Commit(FlagBox("Translucent reversed", f, 512));
        if (changed) { s.flags = f; doc_.MarkModified(); }
        ImGui::TreePop();
    }
}

void EditorUi::CameraInspector()
{
    BuildCamera &c = doc_.World().camera;
    ImGui::Text("Position (%d, %d, %d), sector %d", static_cast<int>(c.position.x), static_cast<int>(c.position.y),
                static_cast<int>(c.position.z), c.sector);
    int angle = c.angle & 2047;
    const bool changed = ImGui::SliderInt("Angle", &angle, 0, 2047);
    if (Commit(changed))
    {
        c.angle = angle;
        playerAngle_ = angle;
        /**
         * @brief Handles mark modified for this part of NeoBuild.
         * @return The mark modified value.
         */
        doc_.MarkModified();
    }
}

// ---------------------------------------------------------------------------
// Tile browser

std::uint64_t EditorUi::ThumbnailFor(std::size_t tile)
{
    const auto found = thumbnails_.find(tile);
    if (found != thumbnails_.end()) return found->second;
    if (!upload_ || uploadsThisFrame_ >= MaximumThumbnailUploadsPerFrame) return 0;
    const BuildWorld &world = doc_.World();
    if (tile >= world.tiles.size()) return 0;
    const BuildTile &source = world.tiles[tile];
    if (source.width == 0 || source.height == 0 || source.pixels.size() < static_cast<std::size_t>(source.width) * source.height)
        return 0;

    ++uploadsThisFrame_;
    // Tiles are stored column-major, so source pixel (x, y) is pixels[x * height + y].
    // Colour index 255 is transparent. Without a loaded palette a grey ramp is used.
    /**
     * @brief Handles rgba for this part of NeoBuild.
     * @param u The u value used by this operation.
     * @return The rgba value.
     */
    std::vector<std::uint8_t> rgba(static_cast<std::size_t>(source.width) * source.height * 4u);
    for (std::uint32_t y = 0; y < source.height; ++y)
    {
        for (std::uint32_t x = 0; x < source.width; ++x)
        {
            const std::uint8_t index = source.pixels[static_cast<std::size_t>(x) * source.height + y];
            std::uint8_t *out = &rgba[(static_cast<std::size_t>(y) * source.width + x) * 4u];
            if (world.basePaletteValid)
            {
                // Palette entries are 6-bit VGA values.
                out[0] = static_cast<std::uint8_t>(std::min(255, world.basePalette[index * 3u + 0u] * 4));
                out[1] = static_cast<std::uint8_t>(std::min(255, world.basePalette[index * 3u + 1u] * 4));
                out[2] = static_cast<std::uint8_t>(std::min(255, world.basePalette[index * 3u + 2u] * 4));
            } else
            {
                out[0] = out[1] = out[2] = index;
            }
            out[3] = index == 255 ? 0 : 255;
        }
    }
    const std::uint64_t handle = upload_(rgba.data(), static_cast<int>(source.width), static_cast<int>(source.height));
    thumbnails_[tile] = handle;
    return handle;
}

void EditorUi::DrawTileBrowser()
{
    ImGui::SetNextWindowSize(ImVec2(340.0f, 460.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Tiles", &showTiles_))
    {
        const BuildWorld &world = doc_.World();
        std::vector<std::size_t> valid;
        for (std::size_t i = 0; i < world.tiles.size(); ++i)
            if (world.tiles[i].width > 0 && world.tiles[i].height > 0) valid.push_back(i);

        if (valid.empty())
        {
            ImGui::TextWrapped("No tiles are loaded. Use File > Game folder..., or start the editor with --game <directory> pointing at a folder with tiles000.art or a GRP.");
        } else
        {
            ImGui::Text("%zu tiles, current %d", valid.size(), currentTile_);
            ImGui::SetNextItemWidth(100.0f);
            ImGui::InputInt("Go to tile", &tileFilter_, 0, 0);
            ImGui::SameLine();
            if (ImGui::Button("Go"))
            {
                const auto at = std::lower_bound(valid.begin(), valid.end(), static_cast<std::size_t>(std::max(0, tileFilter_)));
                tilePage_ = static_cast<int>(at - valid.begin());
            }
            const int perPage = 120;
            const int maxPage = std::max(0, static_cast<int>(valid.size()) - 1);
            tilePage_ = std::clamp(tilePage_, 0, maxPage);
            if (ImGui::Button("<<")) tilePage_ = std::max(0, tilePage_ - perPage);
            ImGui::SameLine();
            if (ImGui::Button(">>")) tilePage_ = std::min(maxPage, tilePage_ + perPage);
            ImGui::SameLine();
            ImGui::Text("showing from #%zu", valid[static_cast<std::size_t>(tilePage_)]);

            const float cell = static_cast<float>(TileThumbnailSize) + ImGui::GetStyle().ItemSpacing.x;
            tileColumns_ = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / cell));
            ImGui::BeginChild("tilegrid", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
            int column = 0;
            const std::size_t end = std::min(valid.size(), static_cast<std::size_t>(tilePage_ + perPage));
            for (std::size_t n = static_cast<std::size_t>(tilePage_); n < end; ++n)
            {
                const std::size_t tile = valid[n];
                const BuildTile &sourceTile = world.tiles[tile];
                ImGui::PushID(static_cast<int>(tile));
                const float scale = std::min(static_cast<float>(TileThumbnailSize) / static_cast<float>(sourceTile.width),
                                             static_cast<float>(TileThumbnailSize) / static_cast<float>(sourceTile.height));
                /**
                 * @brief Handles image size for this part of NeoBuild.
                 * @return The image size value.
                 */
                const ImVec2 imageSize(
                    std::max(1.0f, static_cast<float>(sourceTile.width) * std::min(scale, 1.0f)),
                    std::max(1.0f, static_cast<float>(sourceTile.height) * std::min(scale, 1.0f)));
                const ImVec2 padding = ImGui::GetStyle().FramePadding;
                /**
                 * @brief Handles item size for this part of NeoBuild.
                 * @param f The f value used by this operation.
                 * @param f The f value used by this operation.
                 * @return The item size value.
                 */
                const ImVec2 itemSize(imageSize.x + padding.x * 2.0f,
                                      imageSize.y + padding.y * 2.0f);
                const ImVec2 itemPosition = ImGui::GetCursorScreenPos();
                const bool clicked = ImGui::InvisibleButton("tile", itemSize);
                /**
                 * @brief Handles image min for this part of NeoBuild.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The image min value.
                 */
                const ImVec2 imageMin(itemPosition.x + padding.x,
                                       itemPosition.y + padding.y);
                /**
                 * @brief Handles image max for this part of NeoBuild.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The image max value.
                 */
                const ImVec2 imageMax(imageMin.x + imageSize.x,
                                       imageMin.y + imageSize.y);
                const std::uint64_t handle = ThumbnailFor(tile);
                if (handle != 0)
                    ImGui::GetWindowDrawList()->AddImage(
                        /**
                         * @brief Handles im texture ref for this part of NeoBuild.
                         * @return The im texture ref value.
                         */
                        ImTextureRef(static_cast<ImTextureID>(handle)), imageMin, imageMax);
                else
                    ImGui::GetWindowDrawList()->AddText(
                        /**
                         * @brief Handles im vec2 for this part of NeoBuild.
                         * @param f The f value used by this operation.
                         * @param f The f value used by this operation.
                         * @return The im vec2 value.
                         */
                        ImVec2(imageMin.x + 4.0f, imageMin.y + 4.0f),
                        ImGui::GetColorU32(ImGuiCol_Text), "?");

                if (currentTile_ == static_cast<int>(tile))
                    ImGui::GetWindowDrawList()->AddRect(imageMin, imageMax,
                        /**
                         * @brief Handles im_col32 for this part of NeoBuild.
                         * @return The im_col32 value.
                         */
                        IM_COL32(245, 205, 92, 255), 0.0f, 0, 2.0f);
                if (clicked) currentTile_ = static_cast<int>(tile);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("Tile %zu (%ux%u)", tile, sourceTile.width, sourceTile.height);
                ImGui::PopID();
                if (++column < tileColumns_) ImGui::SameLine();
                else column = 0;
            }
            ImGui::EndChild();
        }
    }
    ImGui::End();
}

// ---------------------------------------------------------------------------
// Messages and dialogs

void EditorUi::DrawMessages()
{
    ImGui::SetNextWindowSize(ImVec2(720.0f, 210.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Output", &showOutput_))
    {
        if (ImGui::BeginTabBar("OutputTabs"))
        {
            if (ImGui::BeginTabItem("Messages"))
            {
                ImGui::BeginChild("MessageLines", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
                for (const std::string &message : messages_)
                    ImGui::TextUnformatted(message.c_str());
                if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                    ImGui::SetScrollHereY(1.0f);
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            if (ImGui::BeginTabItem("Console"))
            {
                /**
                 * @brief Draws console using the supplied position and size.
                 * @return The draw console value.
                 */
                DrawConsole();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    if (showProblems_)
    {
        ImGui::SetNextWindowSize(ImVec2(480.0f, 260.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Map check", &showProblems_))
        {
            if (problems_.empty()) ImGui::TextUnformatted("No problems found.");
            for (const std::string &problem : problems_)
                ImGui::BulletText("%s", problem.c_str());
        }
        ImGui::End();
    }
}

void EditorUi::SetDataCallbacks(DataScanner scanner, DataLoader loader)
{
    dataScanner_ = std::move(scanner);
    dataLoader_ = std::move(loader);
}

void EditorUi::PromptForData(std::vector<EditorDataCandidate> candidates)
{
    // One key per candidate, A through Z.
    constexpr std::size_t MaxCandidates = 26;
    if (candidates.size() > MaxCandidates) candidates.resize(MaxCandidates);
    dataCandidates_ = std::move(candidates);
    openDataPopup_ = true;
}

void EditorUi::DrawDataPrompt()
{
    if (openDataPopup_)
    {
        ImGui::OpenPopup("Select game folder");
        openDataPopup_ = false;
    }
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    bool open = true;
    if (!ImGui::BeginPopupModal("Select game folder", &open, ImGuiWindowFlags_AlwaysAutoResize)) return;

    if (dataCandidates_.empty())
    {
        ImGui::TextUnformatted("No game folder was found.");
        ImGui::TextUnformatted("Browse to a folder containing TILES000.ART or a GRP archive.");
    } else
    {
        ImGui::TextUnformatted("Choose the folder with TILES000.ART (press the letter or click):");
        ImGui::Separator();
    }

    int chosen = -1;
    for (std::size_t i = 0; i < dataCandidates_.size(); ++i)
    {
        const char letter = static_cast<char>('A' + i);
        const EditorDataCandidate &candidate = dataCandidates_[i];
        const std::string line = std::string(1, letter) + "   " + candidate.directory.string() + "   (" + candidate.label + ")";
        if (ImGui::Selectable(line.c_str(), false)) chosen = static_cast<int>(i);
        if (ImGui::IsKeyPressed(static_cast<ImGuiKey>(ImGuiKey_A + static_cast<int>(i)), false)) chosen = static_cast<int>(i);
    }

    ImGui::Separator();
    if (ImGui::Button("Browse..."))
    {
        dialogDirectory_ = fs::current_path();
        openGameFolderPopup_ = true;
        ImGui::CloseCurrentPopup();
    }
    ImGui::SameLine();
    if (ImGui::Button("Rescan") && dataScanner_)
        dataCandidates_ = dataScanner_();
    ImGui::SameLine();
    if (ImGui::Button("Skip") || ImGui::IsKeyPressed(ImGuiKey_Escape, false))
        ImGui::CloseCurrentPopup();

    if (chosen >= 0)
    {
        const EditorDataCandidate candidate = dataCandidates_[static_cast<std::size_t>(chosen)];
        std::string error;
        if (dataLoader_ && dataLoader_(candidate, &error))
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
            // Thumbnails already queued for this frame still use the old textures.
            clearTexturesNextFrame_ = true;
        /**
         * @brief Handles post for this part of NeoBuild.
         * @param error Receives a readable explanation if the operation fails.
         * @return The post value.
         */
        } else Post(error.empty() ? std::string("Could not load game data") : error);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void EditorUi::DrawDialogs()
{
    /**
     * @brief Draws data prompt using the supplied position and size.
     * @return The draw data prompt value.
     */
    DrawDataPrompt();
    /**
     * @brief Draws game folder picker using the supplied position and size.
     * @return The draw game folder picker value.
     */
    DrawGameFolderPicker();
    if (openUnsavedPopup_)
    {
        ImGui::OpenPopup("Unsaved changes");
        openUnsavedPopup_ = false;
    }
    if (ImGui::BeginPopupModal("Unsaved changes", nullptr, ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::TextUnformatted("The map has unsaved changes.");
        if (ImGui::Button("Save"))
        {
            /**
             * @brief Handles do save for this part of NeoBuild.
             * @return The do save value.
             */
            DoSave();
            if (!doc_.IsDirty())
            {
                const Pending action = pending_;
                pending_ = Pending::None;
                ImGui::CloseCurrentPopup();
                /**
                 * @brief Handles run pending for this part of NeoBuild.
                 * @param action The action value used by this operation.
                 * @return The run pending value.
                 */
                RunPending(action);
            } else ImGui::CloseCurrentPopup(); // dialog or failure; the action is dropped
        }
        ImGui::SameLine();
        if (ImGui::Button("Discard"))
        {
            const Pending action = pending_;
            pending_ = Pending::None;
            ImGui::CloseCurrentPopup();
            // Treated as clean so RunPending proceeds without asking again.
            /**
             * @brief Handles run pending for this part of NeoBuild.
             * @param action The action value used by this operation.
             * @return The run pending value.
             */
            RunPending(action);
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel"))
        {
            pending_ = Pending::None;
            ImGui::CloseCurrentPopup();
        }
        ImGui::EndPopup();
    }

    if (openDialogPopup_)
    {
        ImGui::OpenPopup("File");
        openDialogPopup_ = false;
    }
    ImGui::SetNextWindowSize(ImVec2(520.0f, 420.0f), ImGuiCond_Appearing);
    bool open = true;
    if (ImGui::BeginPopupModal("File", &open))
    {
        const bool saving = dialogMode_ == DialogMode::SaveAs;
        ImGui::TextUnformatted(saving ? "Save map as" : "Open map");
        ImGui::TextUnformatted(dialogDirectory_.string().c_str());

        std::error_code ec;
        if (ImGui::Button("Up"))
        {
            const fs::path parent = dialogDirectory_.parent_path();
            if (!parent.empty() && parent != dialogDirectory_) dialogDirectory_ = parent;
        }

        std::vector<fs::path> directories;
        std::vector<fs::path> files;
        for (fs::directory_iterator it(dialogDirectory_, fs::directory_options::skip_permission_denied, ec), end; !ec && it != end; it.increment(ec))
        {
            std::error_code entryError;
            if (it->is_directory(entryError)) directories.push_back(it->path());
            else
            {
                std::string extension = it->path().extension().string();
                std::transform(extension.begin(), extension.end(), extension.begin(),
                               [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
                if (extension == ".map") files.push_back(it->path());
            }
        }
        std::sort(directories.begin(), directories.end());
        std::sort(files.begin(), files.end());

        ImGui::BeginChild("entries", ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing() * 2.0f), ImGuiChildFlags_Borders);
        for (const fs::path &directory : directories)
        {
            const std::string label = "[" + directory.filename().string() + "]";
            if (ImGui::Selectable(label.c_str(), false, ImGuiSelectableFlags_NoAutoClosePopups)) dialogDirectory_ = directory;
        }
        bool chosen = false;
        for (const fs::path &file : files)
        {
            if (ImGui::Selectable(file.filename().string().c_str(), dialogName_ == file.filename().string(), ImGuiSelectableFlags_AllowDoubleClick | ImGuiSelectableFlags_NoAutoClosePopups))
            {
                dialogName_ = file.filename().string();
                if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) chosen = true;
            }
        }
        ImGui::EndChild();

        char buffer[260];
        std::snprintf(buffer, sizeof buffer, "%s", dialogName_.c_str());
        if (ImGui::InputText("File name", buffer, sizeof buffer)) dialogName_ = buffer;
        ImGui::SameLine();
        if (ImGui::Button(saving ? "Save" : "Open")) chosen = true;
        ImGui::SameLine();
        if (ImGui::Button("Cancel")) open = false;

        if (chosen && !dialogName_.empty())
        {
            fs::path path = dialogDirectory_ / dialogName_;
            if (saving && path.extension().empty()) path += ".map";
            if (saving) DoSaveAs(path);
            /**
             * @brief Handles do open for this part of NeoBuild.
             * @param path File path used by this operation.
             * @return The do open value.
             */
            else DoOpen(path);
            open = false;
        }
        if (!open) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
