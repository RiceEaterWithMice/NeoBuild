#include "EditorUi.h"
#include "IconsFontAwesome6.h"
#include "../Engine/Platform/BuildPath.h"

#include <imgui_internal.h>

#include <algorithm>
#include <cerrno>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <cstdlib>
#include <system_error>
#include <sstream>

namespace fs = std::filesystem;

static constexpr float PickRadiusPixels = 8.0f;
static constexpr int MaximumThumbnailUploadsPerFrame = 24;
static constexpr std::size_t MaximumMessages = 64;
static constexpr int TileThumbnailSize = 64;

static ImU32 Color(int r, int g, int b, int a = 255)
{
    return IM_COL32(r, g, b, a);
}

static void DrawOutlinedText(ImDrawList *drawList, ImVec2 position, ImU32 color, const char *text)
{
    const ImU32 outline = IM_COL32(0, 0, 0, 235);
    static constexpr ImVec2 offsets[] = {
        ImVec2(-1.0f, -1.0f), ImVec2(0.0f, -1.0f), ImVec2(1.0f, -1.0f),
        ImVec2(-1.0f, 0.0f), ImVec2(1.0f, 0.0f),
        ImVec2(-1.0f, 1.0f), ImVec2(0.0f, 1.0f), ImVec2(1.0f, 1.0f)
    };
    for (const ImVec2 &offset : offsets)
        drawList->AddText(ImVec2(position.x + offset.x, position.y + offset.y), outline, text);
    drawList->AddText(position, color, text);
}

static bool FlagBox(const char *label, std::uint16_t &flags, std::uint16_t bit)
{
    bool on = (flags & bit) != 0;
    if (!ImGui::Checkbox(label, &on)) return false;
    flags = static_cast<std::uint16_t>(on ? (flags | bit) : (flags & ~bit));
    return true;
}

static bool ParseEditorInteger(const std::string &value, long &number)
{
    errno = 0;
    char *end = nullptr;
    const long parsed = std::strtol(value.c_str(), &end, 10);
    if (errno == ERANGE || end == value.c_str() || *end != '\0') return false;
    number = parsed;
    return true;
}

static bool ParseEditorDouble(const std::string &value, double &number)
{
    errno = 0;
    char *end = nullptr;
    const double parsed = std::strtod(value.c_str(), &end);
    if (errno == ERANGE || end == value.c_str() || *end != '\0' || !std::isfinite(parsed))
        return false;
    number = parsed;
    return true;
}

static bool DrawCenteredIconButton(const char *icon, const char *id)
{
    const bool pressed = ImGui::Button(id, ImVec2(24.0f, ImGui::GetFrameHeight()));

    unsigned int codepoint = 0;
    ImTextCharFromUtf8(&codepoint, icon, nullptr);

    ImFont *font = ImGui::GetFont();
    ImFontBaked *bakedFont = font->GetFontBaked(ImGui::GetFontSize());
    const ImFontGlyph *glyph = bakedFont->FindGlyphNoFallback(static_cast<ImWchar>(codepoint));
    if (glyph && glyph->Visible)
    {
        const ImVec2 itemMin = ImGui::GetItemRectMin();
        const ImVec2 itemMax = ImGui::GetItemRectMax();
        const float glyphWidth = glyph->X1 - glyph->X0;
        const float glyphHeight = glyph->Y1 - glyph->Y0;
        const ImVec2 iconPosition(
            itemMin.x + ((itemMax.x - itemMin.x) - glyphWidth) * 0.5f - glyph->X0,
            itemMin.y + ((itemMax.y - itemMin.y) - glyphHeight) * 0.5f - glyph->Y0);
        ImGui::GetWindowDrawList()->AddText(
            font, ImGui::GetFontSize(), iconPosition, ImGui::GetColorU32(ImGuiCol_Text),
            icon, icon + std::strlen(icon));
    }

    return pressed;
}

EditorUi::EditorUi(EditorDocument &document) : doc_(document)
{
    if (ImGui::GetCurrentContext())
        ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    dialogDirectory_ = fs::current_path();
    UpdateTitle();
}

EditorUi::~EditorUi()
{
    if (console_)
        for (const std::string &name : registeredConsoleCommands_)
            console_->UnregisterCommand(name);
    ClearTextures();
}

void EditorUi::SetTextureCallbacks(TextureUploader upload, TextureReleaser release)
{
    ClearTextures();
    upload_ = std::move(upload);
    release_ = std::move(release);
}

void EditorUi::ClearTextures()
{
    if (release_)
        for (const auto &entry : thumbnails_)
            if (entry.second != 0) release_(entry.second);
    thumbnails_.clear();
}

void EditorUi::SetStartDirectory(const fs::path &directory)
{
    std::error_code ec;
    if (fs::is_directory(directory, ec)) dialogDirectory_ = directory;
}

void EditorUi::SetRecentItemsFile(const fs::path &file)
{
    recentItemsFile_ = file;
    LoadRecentItems();
}

void EditorUi::RememberRecentItem(const fs::path &path)
{
    AddRecentItem(path);
}

void EditorUi::LoadRecentItems()
{
    recentItems_.clear();
    if (recentItemsFile_.empty()) return;

    std::ifstream stream(recentItemsFile_);
    std::string line;
    while (std::getline(stream, line) && recentItems_.size() < 12)
    {
        if (line.empty()) continue;
        const fs::path path = BuildPathFromUtf8(line).lexically_normal();
        if (std::find(recentItems_.begin(), recentItems_.end(), path) == recentItems_.end())
            recentItems_.push_back(path);
    }
}

void EditorUi::SaveRecentItems() const
{
    if (recentItemsFile_.empty()) return;
    std::error_code ec;
    fs::create_directories(recentItemsFile_.parent_path(), ec);
    std::ofstream stream(recentItemsFile_, std::ios::trunc);
    if (!stream) return;
    for (const fs::path &path : recentItems_)
        stream << BuildPathToUtf8(path) << '\n';
}

void EditorUi::AddRecentItem(const fs::path &path)
{
    if (path.empty()) return;
    std::error_code ec;
    fs::path absolute = fs::absolute(path, ec);
    if (ec) absolute = path;
    absolute = absolute.lexically_normal();
    recentItems_.erase(std::remove(recentItems_.begin(), recentItems_.end(), absolute),
                       recentItems_.end());
    recentItems_.insert(recentItems_.begin(), absolute);
    if (recentItems_.size() > 12) recentItems_.resize(12);
    SaveRecentItems();
}

void EditorUi::OpenRecentItem(const fs::path &path)
{
    pendingOpenPath_ = path;
    RequestAction(Pending::OpenRecent);
}

void EditorUi::Post(const std::string &message)
{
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
    DoSaveAs(doc_.GetPath());
}

void EditorUi::DoSaveAs(const fs::path &path)
{
    std::string error;
    if (doc_.Save(path, &error))
    {
        Post("Saved " + path.string());
        AddRecentItem(path);
    } else Post("Save failed: " + error);
    UpdateTitle();
}

void EditorUi::DoOpen(const fs::path &path)
{
    std::string error;
    if (doc_.Load(path, &error))
    {
        draft_.clear();
        threeDViewInitialized_ = false;
        if (threeDMode_) InitializeThreeDView();
        const BuildCamera &camera = doc_.World().camera;
        centerX_ = camera.position.x;
        centerY_ = camera.position.y;
        playerAngle_ = camera.angle;
        fitRequested_ = true;
        Post("Opened " + path.string());
        AddRecentItem(path);
        const std::vector<std::string> problems = doc_.Validate();
        if (!problems.empty())
        {
            Post("Map has " + std::to_string(problems.size()) + " problem(s); see Check Map");
            problems_ = problems;
            showProblems_ = true;
        }
    } else Post(error);
    UpdateTitle();
}

void EditorUi::RunPending(Pending action)
{
    switch (action)
    {
    case Pending::New:
        doc_.New();
        draft_.clear();
        threeDViewInitialized_ = false;
        centerX_ = centerY_ = 0.0;
        Post("New map");
        break;
    case Pending::Open:
        dialogMode_ = DialogMode::Open;
        openDialogPopup_ = true;
        break;
    case Pending::OpenRecent:
    {
        const fs::path path = pendingOpenPath_;
        pendingOpenPath_.clear();
        DoOpen(path);
        break;
    }
    case Pending::Quit:
        quitConfirmed_ = true;
        break;
    case Pending::None:
        break;
    }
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
    RunPending(action);
}

void EditorUi::RequestQuit()
{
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
        ImGui::DockBuilderDockWindow("Game", center);
        ImGui::DockBuilderDockWindow("Map view", center);
        ImGui::DockBuilderDockWindow("Inspector", left);
        ImGui::DockBuilderDockWindow("Tiles", right);
        ImGui::DockBuilderDockWindow("Output", bottom);
        ImGui::DockBuilderFinish(dockspaceId);
    }
    if (threeDMode_ || gameTabSelected_ || selectGameTab_)
        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.0f, 0.0f, 0.0f, 0.0f));
    ImGui::DockSpaceOverViewport(dockspaceId, main, ImGuiDockNodeFlags_PassthruCentralNode);
    if (threeDMode_ || gameTabSelected_ || selectGameTab_)
        ImGui::PopStyleColor();

    HandleShortcuts();
    DrawMenuBar();
    gameViewportVisible_ = false;
    gameViewportHovered_ = false;
    gameViewportFocused_ = false;
    gameViewportBounds_ = { 0.0f, 0.0f, 0.0f, 0.0f };
    DrawViewport();
    if (showInspector_) DrawInspector();
    if (showTiles_) DrawTileBrowser();
    if (showActorsWindow_) DrawActorsWindow();
    if (showOutput_) DrawMessages();
    DrawDialogs();
    DrawSettings();
    TryAutosave();
    UpdateTitle();
}

void EditorUi::HandleShortcuts()
{
    ImGuiIO &io = ImGui::GetIO();
    if (IsConsoleOpen() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    {
        ToggleConsole();
        return;
    }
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
                doc_.BeginEdit();
                // Highest index first so earlier indices stay valid.
                const std::vector<std::int32_t> indices(sel.sprites.rbegin(), sel.sprites.rend());
                for (std::int32_t index : indices) doc_.DeleteSprite(index);
            } else if (sel.sector >= 0)
            {
                doc_.BeginEdit();
                doc_.DeleteSector(sel.sector);
            }
        }
    }
}

void EditorUi::DrawMenuBar()
{
    if (!ImGui::BeginMainMenuBar()) return;
    if (ImGui::BeginMenu(ICON_FA_FILE_LINES " File"))
    {
        if (ImGui::MenuItem(ICON_FA_FILE_CIRCLE_PLUS " New", "Ctrl+N")) RequestAction(Pending::New);
        if (ImGui::MenuItem(ICON_FA_FOLDER_OPEN " Open...", "Ctrl+O")) RequestAction(Pending::Open);
        if (ImGui::MenuItem(ICON_FA_FLOPPY_DISK " Save", "Ctrl+S")) DoSave();
        if (ImGui::MenuItem(ICON_FA_FILE_PEN " Save As..."))
        {
            dialogMode_ = DialogMode::SaveAs;
            dialogName_ = doc_.GetPath().empty() ? std::string("newmap.map") : doc_.GetPath().filename().string();
            openDialogPopup_ = true;
        }
        if (ImGui::BeginMenu(ICON_FA_CLOCK_ROTATE_LEFT " Recent items", !recentItems_.empty()))
        {
            for (std::size_t index = 0; index < recentItems_.size(); ++index)
            {
                ImGui::PushID(static_cast<int>(index));
                const std::string label = std::string(ICON_FA_FILE " ") +
                    recentItems_[index].filename().string();
                if (ImGui::MenuItem(label.c_str())) OpenRecentItem(recentItems_[index]);
                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", recentItems_[index].string().c_str());
                ImGui::PopID();
            }
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_TRASH " Clear recent items"))
            {
                recentItems_.clear();
                SaveRecentItems();
            }
            ImGui::EndMenu();
        }
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_FOLDER_OPEN " Game folder...", nullptr, false, static_cast<bool>(dataScanner_)))
            PromptForData(dataScanner_());
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_POWER_OFF " Quit")) RequestQuit();
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_FA_PEN_TO_SQUARE " Edit"))
    {
        if (ImGui::MenuItem(ICON_FA_ARROW_ROTATE_LEFT " Undo", "Ctrl+Z", false, doc_.CanUndo())) doc_.Undo();
        if (ImGui::MenuItem(ICON_FA_ARROW_ROTATE_RIGHT " Redo", "Ctrl+Y", false, doc_.CanRedo())) doc_.Redo();
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_TRASH " Delete selection", "Del", false, !doc_.Selection().Empty()))
        {
            const EditorSelection &sel = doc_.Selection();
            if (!sel.sprites.empty())
            {
                doc_.BeginEdit();
                const std::vector<std::int32_t> indices(sel.sprites.rbegin(), sel.sprites.rend());
                for (std::int32_t index : indices) doc_.DeleteSprite(index);
            } else if (sel.sector >= 0)
            {
                doc_.BeginEdit();
                doc_.DeleteSector(sel.sector);
            }
        }
        if (ImGui::MenuItem(ICON_FA_LINK " Join coincident walls"))
        {
            doc_.BeginEdit();
            const std::int32_t links = doc_.LinkCoincidentWalls();
            if (links == 0) doc_.DiscardEdit();
            Post("Linked " + std::to_string(links) + " wall pair(s)");
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_FA_TOOLBOX " Tool"))
    {
        if (ImGui::MenuItem(ICON_FA_ARROW_POINTER " Select / move", "1", tool_ == Tool::Select)) SetTool(Tool::Select);
        if (ImGui::MenuItem(ICON_FA_DRAW_POLYGON " Draw sector", "2", tool_ == Tool::DrawSector)) SetTool(Tool::DrawSector);
        if (ImGui::MenuItem(ICON_FA_CUBES " Add sprite", "3", tool_ == Tool::AddSprite)) SetTool(Tool::AddSprite);
        if (ImGui::MenuItem(ICON_FA_FLAG " Player start", "4", tool_ == Tool::PlayerStart)) SetTool(Tool::PlayerStart);
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_FA_GEAR " Settings"))
    {
        if (ImGui::MenuItem(ICON_FA_SLIDERS " Editor settings..."))
            showSettings_ = true;
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_FA_EYE " View"))
    {
        ImGui::MenuItem(ICON_FA_TABLE_CELLS " Grid", "G", &showGrid_);
        ImGui::MenuItem(ICON_FA_MAGNET " Snap to grid", nullptr, &snap_);
        if (ImGui::BeginMenu(ICON_FA_RULER_COMBINED " Grid size"))
        {
            ImGui::SetNextItemWidth(112.0f);
            ImGui::InputInt("Map units", &grid_, 0, 0);
            grid_ = std::clamp(grid_, 1, 8192);
            ImGui::EndMenu();
        }
        ImGui::MenuItem(ICON_FA_CUBES " Sprites", nullptr, &showSprites_);
        ImGui::MenuItem(ICON_FA_PLAY " Simulate world", nullptr, &simulateWorld_);
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_VECTOR_SQUARE " 2D mode", "5", !threeDMode_)) SetThreeDMode(false);
        if (ImGui::MenuItem(ICON_FA_CUBE " 3D mode", "5", threeDMode_)) SetThreeDMode(true);
        ImGui::Separator();
        ImGui::MenuItem(ICON_FA_SLIDERS " Inspector", nullptr, &showInspector_);
        ImGui::MenuItem(ICON_FA_IMAGES " Tiles", nullptr, &showTiles_);
        if (ImGui::MenuItem(ICON_FA_GAMEPAD " Game")) selectGameTab_ = true;
        ImGui::MenuItem(ICON_FA_TERMINAL " Output", nullptr, &showOutput_);
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_CROP_SIMPLE " Fit map to window", "F"))
        {
            if (threeDMode_)
            {
                threeDViewInitialized_ = false;
                InitializeThreeDView();
            } else fitRequested_ = true;
        }
        if (ImGui::MenuItem(ICON_FA_ARROWS_ROTATE " Reset view"))
        {
            centerX_ = centerY_ = 0.0;
            zoom_ = 0.05;
        }
        ImGui::EndMenu();
    }
    if (ImGui::BeginMenu(ICON_FA_MAP " Map"))
    {
        if (ImGui::MenuItem(ICON_FA_LIST " View actors"))
        {
            selectedActorSprite_ = doc_.World().sprites.empty() ? -1 : 0;
            showActorsWindow_ = true;
        }
        ImGui::Separator();
        if (ImGui::MenuItem(ICON_FA_CIRCLE_CHECK " Check map"))
        {
            problems_ = doc_.Validate();
            showProblems_ = true;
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
    const bool mapWindowVisible = ImGui::Begin("Map view", nullptr, viewportFlags);
    ImGuiWindow *activeMapWindow = ImGui::GetCurrentWindow();
    const bool mapTabVisible = mapWindowVisible &&
        (!activeMapWindow->DockIsActive || activeMapWindow->DockTabIsVisible);
    if (mapTabVisible)
    {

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
                if (ImGui::BeginDragDropTarget())
                {
                    if (const ImGuiPayload *payload = ImGui::AcceptDragDropPayload("BUILD_EDITOR_TILE"))
                    {
                        if (payload->DataSize == static_cast<int>(sizeof(int)))
                        {
                            const int tile = *static_cast<const int *>(payload->Data);
                            if (tile >= 0 && static_cast<std::size_t>(tile) < BuildMaxTiles)
                                PlaceDroppedTile(tile, origin, size);
                        }
                    }
                    ImGui::EndDragDropTarget();
                }
                const bool toolbarHovered = DrawFloatingToolbar(origin);
                const bool hovered = !toolbarHovered &&
                    ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) &&
                    ImGui::IsMouseHoveringRect(origin,
                        ImVec2(origin.x + size.x, origin.y + size.y), true);
                ImDrawList *drawList = ImGui::GetWindowDrawList();
                drawList->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), true);
                if (threeDMode_)
                {
                    const double aspect = static_cast<double>(size.x) / size.y;
                    if (std::fabs(aspect - threeDViewAspect_) > 0.001)
                        UpdateThreeDViewAspect(aspect);
                    DrawThreeDGrid(drawList, origin, size);
                    HandleThreeDViewportInput(origin, size, hovered);
                    DrawThreeDSelection(drawList, origin, size);
                } else
                {
                    HandleViewportInput(origin, size, hovered);
                    DrawGridAndGeometry(drawList, origin, size);
                }
                drawList->PopClipRect();

                char status[360];
                if (threeDMode_)
                {
                    std::snprintf(status, sizeof status,
                        "3D  x %d  y %d  z %d  angle %d  | sectors %zu walls %zu sprites %zu  | wheel zoom | clip %.3f..%.1f",
                        static_cast<int>(std::lround(editorCamera3D_.position.x)),
                        static_cast<int>(std::lround(editorCamera3D_.position.y)),
                        static_cast<int>(std::lround(editorCamera3D_.position.z)),
                        editorCamera3D_.angle,
                        doc_.World().sectors.size(), doc_.World().walls.size(), doc_.World().sprites.size(),
                        editorCamera3D_.nearClipPlane, editorCamera3D_.farClipPlane);
                    DrawOutlinedText(drawList, ImVec2(origin.x + 8.0f,
                        origin.y + size.y - ImGui::GetTextLineHeight() - 6.0f),
                        Color(210, 215, 225), status);
                    if (tool_ == Tool::DrawSector)
                        DrawOutlinedText(drawList, ImVec2(origin.x + 8.0f,
                            origin.y + size.y - 2.0f * ImGui::GetTextLineHeight() - 8.0f),
                            Color(255, 220, 120), "Sector drawing is available in 2D mode");
                } else
                {
                    const ImVec2 mouse = ImGui::GetIO().MousePos;
                    const double mx = ToMapX(mouse.x, origin.x, size.x);
                    const double my = ToMapY(mouse.y, origin.y, size.y);
                    std::snprintf(status, sizeof status,
                        "2D  x %d  y %d  zoom %.3f  sectors %zu  walls %zu  sprites %zu",
                        static_cast<int>(std::lround(mx)), static_cast<int>(std::lround(my)), zoom_,
                        doc_.World().sectors.size(), doc_.World().walls.size(), doc_.World().sprites.size());
                    DrawOutlinedText(drawList, ImVec2(origin.x + 8.0f,
                        origin.y + size.y - ImGui::GetTextLineHeight() - 6.0f),
                        Color(200, 200, 200), status);
                    if (tool_ == Tool::DrawSector)
                        DrawOutlinedText(drawList, ImVec2(origin.x + 8.0f,
                            origin.y + size.y - 2.0f * ImGui::GetTextLineHeight() - 8.0f),
                            Color(255, 220, 120),
                            "Click to add points, click the first point or press Enter to close, Esc/right-click to cancel");
                }
            
    }
    ImGui::End();

    ImGuiWindow *mapWindow = ImGui::FindWindowByName("Map view");
    if (mapWindow && mapWindow->DockId != 0)
        ImGui::SetNextWindowDockID(mapWindow->DockId, ImGuiCond_FirstUseEver);
    if (selectGameTab_)
    {
        ImGui::SetNextWindowFocus();
        selectGameTab_ = false;
    }
    ImGui::SetNextWindowSize(ImVec2(1100.0f, 720.0f), ImGuiCond_FirstUseEver);
    const bool gameWindowVisible = ImGui::Begin("Game", nullptr, ImGuiWindowFlags_NoBackground);
    ImGuiWindow *gameWindow = ImGui::GetCurrentWindow();
    const bool gameTabVisible = gameWindowVisible &&
        (!gameWindow->DockIsActive || gameWindow->DockTabIsVisible);
    gameTabSelected_ = gameTabVisible;
    if (gameTabVisible)
        DrawGameViewport();
    else
    {
        gameViewportVisible_ = false;
        gameViewportHovered_ = false;
        gameViewportFocused_ = false;
        gameViewportBounds_ = { 0.0f, 0.0f, 0.0f, 0.0f };
    }
    ImGui::End();

    if (selectMapTab_)
    {
        ImGui::SetWindowFocus("Map view");
        selectMapTab_ = false;
    }
}

bool EditorUi::DrawFloatingToolbar(ImVec2 origin)
{
    const float toolbarHeight = threeDMode_ ? 334.0f : 222.0f;
    ImGui::SetNextWindowPos(ImVec2(origin.x + 10.0f, origin.y + 10.0f), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(46.0f, toolbarHeight), ImGuiCond_Always);
    const ImGuiWindowFlags toolbarFlags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse |
        ImGuiWindowFlags_NoFocusOnAppearing;

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(6.0f, 6.0f));
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 5.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 4.0f));
    ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(0.035f, 0.04f, 0.055f, 0.50f));
    ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.28f, 0.32f, 0.40f, 0.45f));
    const bool windowVisible = ImGui::Begin("Editor floating toolbar", nullptr, toolbarFlags);
    bool toolbarHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);

    if (windowVisible)
    {
        const auto toolButton = [&](const char *id, const char *glyph,
                                    const char *description, bool active,
                                    auto action)
        {
            ImGui::PushID(id);
            if (active)
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.18f, 0.39f, 0.59f, 1.0f));
            if (ImGui::Button(glyph, ImVec2(34.0f, 30.0f)))
                action();
            if (active)
                ImGui::PopStyleColor();
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", description);
            ImGui::PopID();
        };

        toolButton("Mode2D", ICON_FA_VECTOR_SQUARE, "2D view", !threeDMode_,
            [&]() { SetThreeDMode(false); });
        toolButton("Mode3D", ICON_FA_CUBE, "3D view", threeDMode_,
            [&]() { SetThreeDMode(true); });
        ImGui::Separator();
        toolButton("Select", ICON_FA_ARROW_POINTER, "Select and move", tool_ == Tool::Select,
            [&]() { SetTool(Tool::Select); });
        toolButton("Sector", ICON_FA_DRAW_POLYGON, "Draw sector (2D)", tool_ == Tool::DrawSector,
            [&]() { SetTool(Tool::DrawSector); });
        toolButton("Sprite", ICON_FA_CUBES, "Add sprite", tool_ == Tool::AddSprite,
            [&]() { SetTool(Tool::AddSprite); });
        toolButton("PlayerStart", ICON_FA_FLAG, "Set player start", tool_ == Tool::PlayerStart,
            [&]() { SetTool(Tool::PlayerStart); });

        if (threeDMode_)
        {
            ImGui::Separator();
            toolButton("Move", ICON_FA_ARROWS_UP_DOWN_LEFT_RIGHT, "Move gizmo", threeDGizmoOperation_ == 0,
                [&]() { threeDGizmoOperation_ = 0; });
            toolButton("Rotate", ICON_FA_ROTATE, "Rotate gizmo", threeDGizmoOperation_ == 1,
                [&]() { threeDGizmoOperation_ = 1; });
            toolButton("Scale", ICON_FA_EXPAND, "Scale gizmo", threeDGizmoOperation_ == 2,
                [&]() { threeDGizmoOperation_ = 2; });
        }
    }

    toolbarHovered = toolbarHovered || ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
    ImGui::End();
    ImGui::PopStyleColor(2);
    ImGui::PopStyleVar(3);
    return toolbarHovered;
}

void EditorUi::FinishSectorDraft()
{
    if (draft_.size() < 3)
    {
        Post("A sector needs at least three points");
        return;
    }
    std::string error;
    doc_.BeginEdit();
    const std::int32_t sector = doc_.AddSector(draft_, newCeilingZ_, newFloorZ_,
                                               static_cast<std::int16_t>(currentTile_),
                                               static_cast<std::int16_t>(currentTile_),
                                               static_cast<std::int16_t>(currentTile_), &error);
    if (sector < 0)
    {
        doc_.DiscardEdit();
        Post("Cannot create sector: " + error);
        return;
    }
    draft_.clear();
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
        const double factor = std::pow(1.15, static_cast<double>(io.MouseWheel) * cameraZoomSpeed_);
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
                sel.vertices.insert(vertex);
                sel.sector = doc_.SectorOfWall(vertex);
                dragVertex_ = vertex;
                dragging_ = true;
            } else if (sprite >= 0)
            {
                sel.sprites.insert(sprite);
                dragSprite_ = sprite;
                dragging_ = true;
            } else
            {
                const std::int32_t wall = doc_.PickWall(mapX, mapY, pickRadius);
                if (wall >= 0 && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left))
                {
                    doc_.BeginEdit();
                    if (doc_.SplitWall(wall, snapX, snapY) < 0) doc_.DiscardEdit();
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
            } else if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f))
            {
                if (dragVertex_ >= 0)
                {
                    const BuildWall &w = doc_.World().walls[static_cast<std::size_t>(dragVertex_)];
                    if (w.x != snapX || w.y != snapY)
                    {
                        if (!dragEditStarted_) { doc_.BeginEdit(); dragEditStarted_ = true; }
                        doc_.MoveVertex(dragVertex_, snapX, snapY);
                    }
                } else if (dragSprite_ >= 0)
                {
                    const BuildSprite &s = doc_.World().sprites[static_cast<std::size_t>(dragSprite_)];
                    if (static_cast<std::int32_t>(s.position.x) != snapX || static_cast<std::int32_t>(s.position.y) != snapY)
                    {
                        if (!dragEditStarted_) { doc_.BeginEdit(); dragEditStarted_ = true; }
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
            doc_.BeginEdit();
            if (doc_.AddSprite(snapX, snapY, static_cast<std::int16_t>(currentTile_)) < 0)
            {
                doc_.DiscardEdit();
                Post("Sprites must be placed inside a sector");
            }
        }
        break;

    case Tool::PlayerStart:
        if (leftClicked)
        {
            doc_.BeginEdit();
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
            drawList->AddLine(ImVec2(sx, origin.y), ImVec2(sx, origin.y + size.y), major ? Color(60, 64, 72) : Color(38, 41, 47));
        }
        for (double y = std::floor(top / step) * step; y <= bottom; y += step)
        {
            const float sy = ToScreenY(y, origin.y, size.y);
            const bool major = std::fmod(std::fabs(y), step * 8.0) < 0.5;
            drawList->AddLine(ImVec2(origin.x, sy), ImVec2(origin.x + size.x, sy), major ? Color(60, 64, 72) : Color(38, 41, 47));
        }
        const float ax = ToScreenX(0.0, origin.x, size.x);
        const float ay = ToScreenY(0.0, origin.y, size.y);
        drawList->AddLine(ImVec2(ax, origin.y), ImVec2(ax, origin.y + size.y), Color(90, 50, 50));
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
            drawList->AddLine(screen(wall), screen(next), color, thickness);
        }
    }

    for (std::size_t i = 0; i < world.walls.size(); ++i)
    {
        const ImVec2 p = screen(world.walls[i]);
        const bool selected = sel.vertices.count(static_cast<std::int32_t>(i)) != 0;
        const float r = selected ? 4.0f : 2.5f;
        drawList->AddRectFilled(ImVec2(p.x - r, p.y - r), ImVec2(p.x + r, p.y + r), selected ? Color(90, 220, 255) : Color(150, 150, 160));
    }

    if (showSprites_)
    {
        for (std::size_t i = 0; i < world.sprites.size(); ++i)
        {
            const BuildSprite &sprite = world.sprites[i];
            const ImVec2 p(ToScreenX(sprite.position.x, origin.x, size.x), ToScreenY(sprite.position.y, origin.y, size.y));
            const bool selected = sel.sprites.count(static_cast<std::int32_t>(i)) != 0;
            drawList->AddCircleFilled(p, selected ? 5.0f : 3.5f, selected ? Color(90, 220, 255) : Color(110, 190, 110));
            const double radians = static_cast<double>(sprite.angle & 2047) * 3.14159265358979323846 / 1024.0;
            drawList->AddLine(p, ImVec2(p.x + static_cast<float>(std::cos(radians)) * 12.0f, p.y + static_cast<float>(std::sin(radians)) * 12.0f),
                              Color(110, 190, 110));
        }
    }

    // Player start.
    {
        const BuildCamera &camera = world.camera;
        const ImVec2 p(ToScreenX(camera.position.x, origin.x, size.x), ToScreenY(camera.position.y, origin.y, size.y));
        const double radians = static_cast<double>(camera.angle & 2047) * 3.14159265358979323846 / 1024.0;
        const float dx = static_cast<float>(std::cos(radians));
        const float dy = static_cast<float>(std::sin(radians));
        drawList->AddTriangleFilled(ImVec2(p.x + dx * 12.0f, p.y + dy * 12.0f),
                                    ImVec2(p.x - dx * 6.0f - dy * 6.0f, p.y - dy * 6.0f + dx * 6.0f),
                                    ImVec2(p.x - dx * 6.0f + dy * 6.0f, p.y - dy * 6.0f - dx * 6.0f),
                                    camera.sector >= 0 ? Color(255, 240, 120) : Color(255, 80, 80));
    }

    // Sector being drawn.
    if (tool_ == Tool::DrawSector && !draft_.empty())
    {
        for (std::size_t i = 0; i + 1 < draft_.size(); ++i)
            drawList->AddLine(ImVec2(ToScreenX(draft_[i].x, origin.x, size.x), ToScreenY(draft_[i].y, origin.y, size.y)),
                              ImVec2(ToScreenX(draft_[i + 1].x, origin.x, size.x), ToScreenY(draft_[i + 1].y, origin.y, size.y)),
                              Color(120, 255, 160), 2.0f);
        const ImVec2 last(ToScreenX(draft_.back().x, origin.x, size.x), ToScreenY(draft_.back().y, origin.y, size.y));
        drawList->AddLine(last, ImGui::GetIO().MousePos, Color(120, 255, 160, 120));
        for (const EditorPoint &p : draft_)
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
    if (doc_.Selection().surface == EditorSelection::Surface::Floor)
        ImGui::Text("Selected face: Floor");
    else if (doc_.Selection().surface == EditorSelection::Surface::Ceiling)
        ImGui::Text("Selected face: Ceiling");

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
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

    intField("Ceiling tile", s.ceilingTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##ceiling")) { doc_.BeginEdit(); s.ceilingTexture = static_cast<std::int16_t>(currentTile_); }
    intField("Floor tile", s.floorTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##floor")) { doc_.BeginEdit(); s.floorTexture = static_cast<std::int16_t>(currentTile_); }
    intField("Ceiling shade", s.ceilingShade, -128, 127);
    intField("Floor shade", s.floorShade, -128, 127);
    intField("Ceiling palette", s.ceilingPalette, 0, 255);
    intField("Floor palette", s.floorPalette, 0, 255);
    intField("Ceiling slope", s.ceilingSlope, -32768, 32767);
    intField("Floor slope", s.floorSlope, -32768, 32767);
    intField("Visibility", s.visibility, -128, 127);
    intField("Lotag", s.lotag, -32768, 32767);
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
            doc_.MarkModified();
        else
            doc_.DiscardEdit();
    }

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
            doc_.MarkModified();
        }
    };

    intField("Tile", w.texture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##wall")) { doc_.BeginEdit(); w.texture = static_cast<std::int16_t>(currentTile_); }
    intField("Over tile", w.overTexture, -1, static_cast<int>(BuildMaxTiles) - 1);
    intField("Shade", w.shade, -128, 127);
    intField("Palette", w.palette, 0, 255);
    intField("X repeat", w.xRepeat, 0, 255);
    intField("Y repeat", w.yRepeat, 0, 255);
    intField("X pan", w.xPan, 0, 255);
    intField("Y pan", w.yPan, 0, 255);
    intField("Lotag", w.lotag, -32768, 32767);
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
            doc_.MarkModified();
        else
            doc_.DiscardEdit();
    }

    const auto intField = [this](const char *label, auto &field, int minimum, int maximum)
    {
        int value = field;
        const bool changed = ImGui::DragInt(label, &value, 1.0f, minimum, maximum);
        if (Commit(changed))
        {
            field = static_cast<std::remove_reference_t<decltype(field)>>(std::clamp(value, minimum, maximum));
            doc_.MarkModified();
        }
    };

    {
        int z = static_cast<int>(s.position.z);
        const bool changed = ImGui::DragInt("Z", &z, 16.0f, -(1 << 22), 1 << 22);
        if (Commit(changed)) { s.position.z = z; doc_.MarkModified(); }
    }
    intField("Tile", s.texture, -1, static_cast<int>(BuildMaxTiles) - 1);
    ImGui::SameLine();
    if (ImGui::SmallButton("Use##sprite")) { doc_.BeginEdit(); s.texture = static_cast<std::int16_t>(currentTile_); }
    intField("Angle", s.angle, 0, 2047);
    intField("Shade", s.shade, -128, 127);
    intField("Palette", s.palette, 0, 255);
    intField("X repeat", s.xRepeat, 0, 255);
    intField("Y repeat", s.yRepeat, 0, 255);
    intField("X offset", s.xOffset, -128, 127);
    intField("Y offset", s.yOffset, -128, 127);
    intField("Clip distance", s.clipDistance, 0, 255);
    intField("Lotag", s.lotag, -32768, 32767);
    intField("Hitag", s.hitag, -32768, 32767);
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
        const std::size_t tileCount = std::max(world.tiles.size(), world.artTiles.size());
        for (std::size_t i = 0; i < tileCount; ++i)
        {
            const bool archiveEntry = i < world.artTiles.size() && world.artTiles[i].valid;
            const bool drawable = i < world.tiles.size() &&
                world.tiles[i].width > 0 && world.tiles[i].height > 0 &&
                world.tiles[i].pixels.size() >=
                    static_cast<std::size_t>(world.tiles[i].width) * world.tiles[i].height;
            if (!archiveEntry && !drawable) continue;
            if (!showEmptyTiles_ && !drawable) continue;
            valid.push_back(i);
        }

        if (valid.empty())
        {
            ImGui::TextWrapped(showEmptyTiles_
                ? "No tiles are loaded. Use File > Game folder..., or start the editor with --game <directory> pointing at a game project folder."
                : "No drawable tiles are available. Enable Show empty tiles in the Tiles window to browse empty ART frames.");
        } else
        {
            ImGui::Checkbox("Show empty tiles", &showEmptyTiles_);
            const int perPage = 120;
            const int maxPage = std::max(0, static_cast<int>(valid.size()) - 1);
            tilePage_ = std::clamp(tilePage_, 0, maxPage);

            ImGui::TextUnformatted("Go to tile");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(64.0f);
            ImGui::InputInt("##GoToTile", &tileFilter_, 0, 0);
            ImGui::SameLine();
            if (DrawCenteredIconButton(ICON_FA_MAGNIFYING_GLASS, "##GoToTileButton"))
            {
                const auto at = std::lower_bound(valid.begin(), valid.end(), static_cast<std::size_t>(std::max(0, tileFilter_)));
                tilePage_ = static_cast<int>(at - valid.begin());
            }
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Go to tile");
            ImGui::SameLine();
            if (DrawCenteredIconButton(ICON_FA_CHEVRON_LEFT, "##PreviousTilePage"))
                tilePage_ = std::max(0, tilePage_ - perPage);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Previous page");
            ImGui::SameLine();
            if (DrawCenteredIconButton(ICON_FA_CHEVRON_RIGHT, "##NextTilePage"))
                tilePage_ = std::min(maxPage, tilePage_ + perPage);
            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("Next page");
            ImGui::SameLine();
            ImGui::TextDisabled("showing from #%zu", valid[static_cast<std::size_t>(tilePage_)]);

            const float cell = static_cast<float>(TileThumbnailSize) + ImGui::GetStyle().ItemSpacing.x;
            tileColumns_ = std::max(1, static_cast<int>(ImGui::GetContentRegionAvail().x / cell));
            ImGui::BeginChild("tilegrid", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
            int column = 0;
            const std::size_t end = std::min(valid.size(), static_cast<std::size_t>(tilePage_ + perPage));
            for (std::size_t n = static_cast<std::size_t>(tilePage_); n < end; ++n)
            {
                const std::size_t tile = valid[n];
                const BuildTile *sourceTile = tile < world.tiles.size() ? &world.tiles[tile] : nullptr;
                const bool drawable = sourceTile && sourceTile->width > 0 &&
                    sourceTile->height > 0 && sourceTile->pixels.size() >=
                    static_cast<std::size_t>(sourceTile->width) * sourceTile->height;
                const BuildArtTileInfo *archiveInfo = tile < world.artTiles.size()
                    ? &world.artTiles[tile] : nullptr;
                ImGui::PushID(static_cast<int>(tile));
                const float scale = drawable
                    ? std::min(static_cast<float>(TileThumbnailSize) / static_cast<float>(sourceTile->width),
                               static_cast<float>(TileThumbnailSize) / static_cast<float>(sourceTile->height))
                    : 1.0f;
                const ImVec2 imageSize(
                    drawable ? std::max(1.0f, static_cast<float>(sourceTile->width) * std::min(scale, 1.0f))
                             : static_cast<float>(TileThumbnailSize),
                    drawable ? std::max(1.0f, static_cast<float>(sourceTile->height) * std::min(scale, 1.0f))
                             : static_cast<float>(TileThumbnailSize));
                const ImVec2 padding = ImGui::GetStyle().FramePadding;
                const ImVec2 itemSize(imageSize.x + padding.x * 2.0f,
                                      imageSize.y + padding.y * 2.0f);
                const ImVec2 itemPosition = ImGui::GetCursorScreenPos();
                const bool clicked = ImGui::InvisibleButton("tile", itemSize);
                if (drawable && ImGui::BeginDragDropSource())
                {
                    const int payload = static_cast<int>(tile);
                    ImGui::SetDragDropPayload("BUILD_EDITOR_TILE", &payload, sizeof(payload));
                    ImGui::Text("Tile %zu", tile);
                    ImGui::EndDragDropSource();
                }
                const ImVec2 imageMin(itemPosition.x + padding.x,
                                       itemPosition.y + padding.y);
                const ImVec2 imageMax(imageMin.x + imageSize.x,
                                       imageMin.y + imageSize.y);
                const std::uint64_t handle = ThumbnailFor(tile);
                if (handle != 0)
                    ImGui::GetWindowDrawList()->AddImage(
                        ImTextureRef(static_cast<ImTextureID>(handle)), imageMin, imageMax);
                else
                {
                    ImDrawList *drawList = ImGui::GetWindowDrawList();
                    drawList->AddRectFilled(imageMin, imageMax, IM_COL32(35, 39, 47, 255));
                    drawList->AddText(ImVec2(imageMin.x + 8.0f, imageMin.y + 24.0f),
                        IM_COL32(190, 195, 205, 255), drawable ? "NO PREVIEW" : "EMPTY");
                }
                char tileLabel[32];
                std::snprintf(tileLabel, sizeof tileLabel, "%zu", tile);
                ImGui::GetWindowDrawList()->AddText(
                    ImVec2(imageMin.x + 2.0f, imageMax.y - ImGui::GetTextLineHeight()),
                    IM_COL32(235, 235, 240, 255), tileLabel);

                if (currentTile_ == static_cast<int>(tile))
                    ImGui::GetWindowDrawList()->AddRect(imageMin, imageMax,
                        IM_COL32(245, 205, 92, 255), 0.0f, 0, 2.0f);
                if (clicked) currentTile_ = static_cast<int>(tile);
                if (ImGui::IsItemHovered())
                {
                    if (archiveInfo && archiveInfo->valid)
                        ImGui::SetTooltip("Tile %zu | ART archive %d | %dx%d | animation 0x%08X%s",
                            tile, static_cast<int>(archiveInfo->archive),
                            static_cast<int>(archiveInfo->width), static_cast<int>(archiveInfo->height),
                            archiveInfo->animation, drawable ? "" : " | empty frame");
                    else
                        ImGui::SetTooltip("Tile %zu (%ux%u)%s", tile,
                            drawable ? sourceTile->width : 0u,
                            drawable ? sourceTile->height : 0u,
                            drawable ? "" : " | no pixel data");
                }
                ImGui::PopID();
                if (++column < tileColumns_) ImGui::SameLine();
                else column = 0;
            }
            ImGui::EndChild();
        }
    }
    ImGui::End();
}

void EditorUi::DrawGameViewport()
{
    gameViewportVisible_ = false;
    gameViewportHovered_ = false;
    gameViewportFocused_ = false;
    gameViewportBounds_ = { 0.0f, 0.0f, 0.0f, 0.0f };

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImVec2 size = ImGui::GetContentRegionAvail();
    size.x = std::max(size.x, 16.0f);
    size.y = std::max(size.y, 16.0f);
    gameViewportBounds_ = { origin.x, origin.y, size.x, size.y };
    ImGui::Dummy(size);
    gameViewportHovered_ = ImGui::IsItemHovered();
    gameViewportFocused_ = ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows);
    gameViewportVisible_ = size.x > 16.0f && size.y > 16.0f;

    const ImVec2 ControlSize(40.0f, 36.0f);
    constexpr float ControlSpacing = 8.0f;
    constexpr float ControlTopPadding = 10.0f;
    const float ControlWidth = ControlSize.x * 3.0f + ControlSpacing * 2.0f;
    const ImVec2 controlStart(
        origin.x + (size.x - ControlWidth) * 0.5f,
        origin.y + ControlTopPadding);
    ImGui::SetCursorScreenPos(controlStart);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_Button, IM_COL32(35, 42, 54, 225));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, IM_COL32(65, 82, 105, 245));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, IM_COL32(82, 112, 145, 255));

    ImGui::BeginDisabled(gameActive_);
    if (ImGui::Button(ICON_FA_PLAY "##GamePlay", ControlSize))
    {
        if (LoadGameModule()) selectGameTab_ = true;
    }
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Play");

    ImGui::SameLine(0.0f, ControlSpacing);
    ImGui::BeginDisabled(!gameActive_ || gamePaused_);
    if (ImGui::Button(ICON_FA_STOP "##GameStop", ControlSize))
        gamePaused_ = true;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Stop simulation");

    ImGui::SameLine(0.0f, ControlSpacing);
    ImGui::BeginDisabled(!gameActive_ || !gamePaused_);
    if (ImGui::Button(ICON_FA_FORWARD "##GameResume", ControlSize))
        gamePaused_ = false;
    ImGui::EndDisabled();
    if (ImGui::IsItemHovered()) ImGui::SetTooltip("Resume");

    ImGui::PopStyleColor(3);
    ImGui::PopStyleVar();
    const ImVec2 controlEnd(controlStart.x + ControlWidth,
                            controlStart.y + ControlSize.y);
    if (ImGui::IsMouseHoveringRect(controlStart, controlEnd, true))
    {
        gameViewportHovered_ = false;
        gameViewportFocused_ = false;
    }

    const BuildWorld &world = doc_.World();
    const bool hasStartPosition = !world.sectors.empty() &&
        world.camera.sector >= 0 &&
        static_cast<std::size_t>(world.camera.sector) < world.sectors.size();
    if (gameActive_ && hasStartPosition && playFromHere_)
    {
        ImGui::SetCursorScreenPos(ImVec2(
            origin.x + (size.x - 120.0f) * 0.5f,
            controlStart.y + ControlSize.y + 8.0f));
        if (ImGui::Button("Play from here", ImVec2(120.0f, 26.0f)))
        {
            std::string error;
            if (!playFromHere_(&error))
                gameStatus_ = error.empty() ? "Could not start the edited map" : error;
            else
                gameStatus_.clear();
        }
        if (ImGui::IsItemHovered())
        {
            gameViewportHovered_ = false;
            gameViewportFocused_ = false;
        }
    }

    if (!gameStatus_.empty() && gameStatus_ != "Game module loaded")
    {
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(origin.x + 12.0f, origin.y + size.y - ImGui::GetTextLineHeight() - 8.0f),
            IM_COL32(235, 195, 120, 255), gameStatus_.c_str());
    }

    if (!gameActive_)
    {
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(origin.x + 18.0f, origin.y + 18.0f),
            IM_COL32(190, 195, 205, 255),
            "Load a game.json manifest to start a separate game session");
    } else if (!doc_.World().sectors.empty() && doc_.World().camera.sector < 0)
    {
        ImGui::GetWindowDrawList()->AddText(
            ImVec2(origin.x + 18.0f, origin.y + 18.0f),
            IM_COL32(235, 195, 120, 255),
            "Set a valid player start in the Map tab to enable Play from here");
    }
}
void EditorUi::SetGameCallbacks(GameStartCallback start, GameStopCallback stop,
                                GamePlayFromHereCallback playFromHere)
{
    startGame_ = std::move(start);
    stopGame_ = std::move(stop);
    playFromHere_ = std::move(playFromHere);
}

void EditorUi::SetGameManifestPath(const std::filesystem::path &path)
{
    const std::string value = BuildPathToUtf8(path);
    if (gameActive_ && std::string(gameManifestPath_.data()) != value)
    {
        if (stopGame_) stopGame_();
        gameActive_ = false;
        gameStatus_ = "Game module stopped";
    }

    gameManifestPath_.fill('\0');
    const std::size_t count = std::min(value.size(), gameManifestPath_.size() - 1);
    std::copy_n(value.data(), count, gameManifestPath_.data());

}

bool EditorUi::LoadGameModule()
{
    if (gameActive_) return true;
    const std::filesystem::path manifestPath =
        BuildPathFromUtf8(gameManifestPath_.data());
    if (manifestPath.empty() || !startGame_)
    {
        gameStatus_ = "Choose a game.json manifest first";
        return false;
    }

    std::string error;
    if (!startGame_(manifestPath, &error))
    {
        gameStatus_ = error.empty() ? "Could not load the game module" : error;
        return false;
    }

    gameActive_ = true;
    gamePaused_ = false;
    gameStatus_ = "Game module loaded";
    return true;
}

std::string EditorUi::GetGameManifestPath() const
{
    return std::string(gameManifestPath_.data());
}

void EditorUi::LoadSettings(const std::string &settings)
{
    std::istringstream stream(settings);
    std::string line;
    while (std::getline(stream, line))
    {
        const std::size_t separator = line.find('=');
        if (separator == std::string::npos) continue;
        const std::string key = line.substr(0, separator);
        const std::string value = line.substr(separator + 1);
        long integer = 0;
        double number = 0.0;

        if (key == "showEmptyTiles") showEmptyTiles_ = value != "0";
        else if (key == "grid" && ParseEditorInteger(value, integer))
            grid_ = static_cast<int>(std::clamp(integer, 1L, 8192L));
        else if (key == "cameraNear" && ParseEditorDouble(value, number))
        {
            editorCamera3D_.nearClipPlane = std::clamp(number, 0.001, 1000.0);
            cameraClipSettingsLoaded_ = true;
        } else if (key == "cameraFar" && ParseEditorDouble(value, number))
        {
            editorCamera3D_.farClipPlane = std::clamp(number, 1.001, 10000000.0);
            cameraClipSettingsLoaded_ = true;
        } else if (key == "cameraMoveSpeed" && ParseEditorDouble(value, number))
            cameraMoveSpeed_ = std::clamp(number, 1.0, 1000000.0);
        else if (key == "cameraZoomSpeed" && ParseEditorDouble(value, number))
            cameraZoomSpeed_ = std::clamp(number, 0.1, 10.0);
        else if (key == "autosaveEnabled") autosaveEnabled_ = value != "0";
        else if (key == "autosaveIntervalMinutes" && ParseEditorInteger(value, integer))
            autosaveIntervalMinutes_ = static_cast<int>(std::clamp(integer, 1L, 60L));
        else if (key == "autosaveFolder") autosaveFolder_ = value;
    }

    editorCamera3D_.farClipPlane = std::max(
        editorCamera3D_.farClipPlane, editorCamera3D_.nearClipPlane + 1.0);
}

std::string EditorUi::SaveSettings() const
{
    std::string settings;
    settings += "showEmptyTiles=" + std::string(showEmptyTiles_ ? "1\n" : "0\n");
    settings += "grid=" + std::to_string(grid_) + "\n";
    settings += "cameraNear=" + std::to_string(editorCamera3D_.nearClipPlane) + "\n";
    settings += "cameraFar=" + std::to_string(editorCamera3D_.farClipPlane) + "\n";
    settings += "cameraMoveSpeed=" + std::to_string(cameraMoveSpeed_) + "\n";
    settings += "cameraZoomSpeed=" + std::to_string(cameraZoomSpeed_) + "\n";
    settings += "autosaveEnabled=" + std::string(autosaveEnabled_ ? "1\n" : "0\n");
    settings += "autosaveIntervalMinutes=" + std::to_string(autosaveIntervalMinutes_) + "\n";
    settings += "autosaveFolder=" + autosaveFolder_ + "\n";
    return settings;
}

void EditorUi::SetProjectDirectory(const std::filesystem::path &directory)
{
    if (projectDirectory_ != directory)
        autosaveFolder_ = "Autosaves";
    projectDirectory_ = directory;
    lastAutosave_ = std::chrono::steady_clock::now();
}

void EditorUi::DrawSettings()
{
    if (!showSettings_) return;
    ImGui::SetNextWindowSize(ImVec2(460.0f, 430.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Editor Settings", &showSettings_, ImGuiWindowFlags_NoDocking))
    {
        if (ImGui::CollapsingHeader(ICON_FA_EYE " Camera and Viewport", ImGuiTreeNodeFlags_DefaultOpen))
        {
            float halfWidth = ImGui::CalcItemWidth() * 0.5f;
            ImGui::PushItemWidth(halfWidth);

            if (ImGui::DragScalar("Near clip", ImGuiDataType_Double,
                &editorCamera3D_.nearClipPlane, 0.01f, nullptr, nullptr, "%.3f"))
                cameraClipSettingsLoaded_ = true;
            editorCamera3D_.nearClipPlane = std::clamp(
                editorCamera3D_.nearClipPlane, 0.001, 1000.0);

            ImGui::SameLine();

            if (ImGui::DragScalar("Far clip", ImGuiDataType_Double,
                &editorCamera3D_.farClipPlane, 16.0f, nullptr, nullptr, "%.1f"))
                cameraClipSettingsLoaded_ = true;
            editorCamera3D_.farClipPlane = std::clamp(editorCamera3D_.farClipPlane,
                editorCamera3D_.nearClipPlane + 1.0, 10000000.0);

            if (ImGui::DragScalar("Move speed", ImGuiDataType_Double,
                &cameraMoveSpeed_, 32.0f, nullptr, nullptr, "%.0f"))
                {}
            cameraMoveSpeed_ = std::clamp(cameraMoveSpeed_, 1.0, 1000000.0);

            ImGui::SameLine();

            if (ImGui::DragScalar("Zoom speed", ImGuiDataType_Double,
                &cameraZoomSpeed_, 0.05f, nullptr, nullptr, "%.2f"))
                {}
            cameraZoomSpeed_ = std::clamp(cameraZoomSpeed_, 0.1, 10.0);

            ImGui::PopItemWidth();
        }

        if (ImGui::CollapsingHeader(ICON_FA_FLOPPY_DISK " Autosave", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::Checkbox("Enable autosaving", &autosaveEnabled_);
            ImGui::SameLine();
            if (ImGui::Button(ICON_FA_FOLDER_OPEN " Use game folder"))
                autosaveFolder_ = "Autosaves";
            ImGui::SameLine();
            ImGui::TextWrapped("Relative folders are resolved from the game folder.");

            float halfWidth = ImGui::CalcItemWidth() * 0.5f;
            ImGui::PushItemWidth(halfWidth);

            ImGui::SliderInt("Save interval (in minutes)", &autosaveIntervalMinutes_, 1, 60);
            ImGui::SameLine();

            char folder[1024]{};
            std::snprintf(folder, sizeof(folder), "%s", autosaveFolder_.c_str());
            if (ImGui::InputText("Folder", folder, sizeof(folder)))
                autosaveFolder_ = folder;

            ImGui::PopItemWidth();
        }
    }
    ImGui::End();
}

void EditorUi::TryAutosave()
{
    if (!autosaveEnabled_ || !doc_.IsDirty() || autosaveFolder_.empty())
        return;

    const auto now = std::chrono::steady_clock::now();
    if (now - lastAutosave_ < std::chrono::minutes(autosaveIntervalMinutes_))
        return;

    std::filesystem::path directory = BuildPathFromUtf8(autosaveFolder_);
    if (directory.is_relative())
    {
        const std::filesystem::path baseDirectory = projectDirectory_.empty()
            ? (doc_.GetPath().empty() ? std::filesystem::current_path() : doc_.GetPath().parent_path())
            : projectDirectory_;
        directory = baseDirectory / directory;
    }

    std::error_code errorCode;
    std::filesystem::create_directories(directory, errorCode);
    if (errorCode)
    {
        lastAutosave_ = now;
        Post("Autosave failed: " + errorCode.message());
        return;
    }

    std::string name = BuildPathToUtf8(doc_.GetPath().stem());
    if (name.empty() && !doc_.World().mapName.empty())
        name = doc_.World().mapName;
    if (name.empty())
        name = "untitled";
    const std::filesystem::path autosavePath = directory / (name + ".autosave.map");

    std::string error;
    if (doc_.SaveCopy(autosavePath, &error))
        Post("Autosaved " + BuildPathToUtf8(autosavePath));
    else
        Post("Autosave failed: " + error);
    lastAutosave_ = now;
}

void EditorUi::SetGameState(bool active, const std::string &status)
{
    gameActive_ = active;
    if (!active) gamePaused_ = false;
    gameStatus_ = status;
}

void EditorUi::DrawActorsWindow()
{
    ImGui::SetNextWindowSize(ImVec2(760.0f, 470.0f), ImGuiCond_FirstUseEver);
    if (ImGui::Begin("View actors", &showActorsWindow_, ImGuiWindowFlags_NoDocking))
    {
        if (ImGui::BeginTabBar("ViewActorsTabs"))
        {
            if (ImGui::BeginTabItem("Placed sprites"))
            {
                const auto &sprites = doc_.World().sprites;
                if (selectedActorSprite_ >= static_cast<std::int32_t>(sprites.size()))
                    selectedActorSprite_ = sprites.empty() ? -1 : 0;

                ImGui::BeginChild("ActorList", ImVec2(270.0f, 0.0f), ImGuiChildFlags_Borders);
                ImGui::Text("%zu placed sprites", sprites.size());
                ImGui::Separator();
                for (std::size_t index = 0; index < sprites.size(); ++index)
                {
                    const BuildSprite &sprite = sprites[index];
                    char label[128];
                    if (sprite.voxelAsset >= 0)
                        std::snprintf(label, sizeof label, "Sprite %zu  |  Voxel %d", index, sprite.voxelAsset);
                    else
                        std::snprintf(label, sizeof label, "Sprite %zu  |  Tile %d", index, sprite.texture);
                    if (ImGui::Selectable(label, selectedActorSprite_ == static_cast<std::int32_t>(index)))
                        selectedActorSprite_ = static_cast<std::int32_t>(index);
                }
                ImGui::EndChild();
                ImGui::SameLine();
                ImGui::BeginChild("ActorPreview", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);
                if (selectedActorSprite_ >= 0 &&
                    static_cast<std::size_t>(selectedActorSprite_) < sprites.size())
                {
                    const BuildSprite &sprite = sprites[static_cast<std::size_t>(selectedActorSprite_)];
                    ImGui::Text("Sprite %d", selectedActorSprite_);
                    ImGui::Separator();
                    if (sprite.texture >= 0)
                    {
                        const std::size_t tile = static_cast<std::size_t>(sprite.texture);
                        const std::uint64_t handle = ThumbnailFor(tile);
                        if (tile < doc_.World().tiles.size())
                        {
                            const BuildTile &source = doc_.World().tiles[tile];
                            if (source.width > 0 && source.height > 0)
                            {
                                const float scale = std::min(
                                    320.0f / static_cast<float>(source.width),
                                    240.0f / static_cast<float>(source.height));
                                const ImVec2 previewSize(source.width * scale, source.height * scale);
                                if (handle != 0)
                                    ImGui::Image(ImTextureRef(static_cast<ImTextureID>(handle)), previewSize);
                                else
                                    ImGui::TextDisabled("Tile pixels are unavailable");
                            } else
                                ImGui::TextDisabled("The assigned ART tile is an empty frame");
                        }
                        ImGui::Text("Tile: %d", sprite.texture);
                    } else if (sprite.voxelAsset >= 0)
                    {
                        ImGui::Text("Voxel asset: %d", sprite.voxelAsset);
                    } else
                    {
                        ImGui::TextDisabled("No tile is assigned to this sprite");
                    }
                    ImGui::Separator();
                    ImGui::Text("Sector: %d", sprite.sector);
                    ImGui::Text("Position: %.0f, %.0f, %.0f",
                        sprite.position.x, sprite.position.y, sprite.position.z);
                    ImGui::Text("Angle: %d", sprite.angle & 2047);
                    ImGui::Text("Repeats: %u x %u", sprite.xRepeat, sprite.yRepeat);
                } else
                {
                    ImGui::TextDisabled("Select a placed sprite to preview its tile");
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("ART archive"))
            {
                const BuildWorld &world = doc_.World();
                std::vector<std::size_t> entries;
                const std::size_t tileCount = std::max(world.tiles.size(), world.artTiles.size());
                entries.reserve(tileCount);
                for (std::size_t tile = 0; tile < tileCount; ++tile)
                {
                    const bool hasArchiveEntry = tile < world.artTiles.size() &&
                        world.artTiles[tile].valid;
                    const bool hasPixels = tile < world.tiles.size() &&
                        world.tiles[tile].width > 0 && world.tiles[tile].height > 0 &&
                        world.tiles[tile].pixels.size() >=
                            static_cast<std::size_t>(world.tiles[tile].width) * world.tiles[tile].height;
                    if (hasArchiveEntry || hasPixels)
                        entries.push_back(tile);
                }

                std::size_t drawableCount = 0;
                for (const std::size_t tile : entries)
                    if (tile < world.tiles.size() && world.tiles[tile].width > 0 &&
                        world.tiles[tile].height > 0)
                        ++drawableCount;

                ImGui::Text("%zu ART entries, %zu with pixels, %zu empty frames",
                    entries.size(), drawableCount, entries.size() - drawableCount);
                ImGui::SetNextItemWidth(110.0f);
                ImGui::InputInt("Find tile", &tileFilter_, 0, 0);
                ImGui::SameLine();
                if (ImGui::Button("Go##ActorTile"))
                    currentTile_ = std::clamp(tileFilter_, 0,
                        static_cast<int>(BuildMaxTiles - 1));

                ImGui::BeginChild("ArtEntryList", ImVec2(270.0f, 0.0f), ImGuiChildFlags_Borders);
                for (const std::size_t tile : entries)
                {
                    ImGui::PushID(static_cast<int>(tile));
                    const bool selected = currentTile_ == static_cast<int>(tile);
                    char label[96];
                    const BuildArtTileInfo *info = tile < world.artTiles.size()
                        ? &world.artTiles[tile] : nullptr;
                    const bool drawable = tile < world.tiles.size() &&
                        world.tiles[tile].width > 0 && world.tiles[tile].height > 0;
                    if (info && info->valid)
                        std::snprintf(label, sizeof label, "%zu  |  ART %u%s",
                            tile, static_cast<unsigned int>(info->archive),
                            drawable ? "" : "  (empty)");
                    else
                        std::snprintf(label, sizeof label, "%zu%s", tile,
                            drawable ? "" : "  (empty)");
                    if (ImGui::Selectable(label, selected))
                        currentTile_ = static_cast<int>(tile);
                    ImGui::PopID();
                }
                ImGui::EndChild();
                ImGui::SameLine();
                ImGui::BeginChild("ArtEntryPreview", ImVec2(0.0f, 0.0f), ImGuiChildFlags_Borders);

                if (currentTile_ >= 0 && static_cast<std::size_t>(currentTile_) < tileCount)
                {
                    const std::size_t tile = static_cast<std::size_t>(currentTile_);
                    const BuildTile *source = tile < world.tiles.size() ? &world.tiles[tile] : nullptr;
                    const BuildArtTileInfo *info = tile < world.artTiles.size()
                        ? &world.artTiles[tile] : nullptr;
                    ImGui::Text("ART tile %d", currentTile_);
                    if (info && info->valid)
                    {
                        ImGui::Text("Archive: %u", static_cast<unsigned int>(info->archive));
                        ImGui::Text("Dimensions: %u x %u",
                            static_cast<unsigned int>(info->width),
                            static_cast<unsigned int>(info->height));
                        ImGui::Text("Animation: 0x%08X", info->animation);
                        ImGui::Text("Animation frames: %u", info->animation & 63u);
                    }
                    ImGui::Separator();
                    const std::uint64_t handle = ThumbnailFor(tile);
                    if (source && source->width > 0 && source->height > 0)
                    {
                        const float scale = std::min(
                            360.0f / static_cast<float>(source->width),
                            280.0f / static_cast<float>(source->height));
                        const ImVec2 previewSize(source->width * scale, source->height * scale);
                        if (handle != 0)
                            ImGui::Image(ImTextureRef(static_cast<ImTextureID>(handle)), previewSize);
                        else
                            ImGui::TextDisabled("Tile pixels are unavailable");
                    } else
                    {
                        ImGui::TextDisabled("This ART entry has no pixel frame to display");
                    }
                } else
                {
                    ImGui::TextDisabled("Select an ART entry to inspect its archive metadata");
                }
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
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
            const bool selectingMessages = selectMessagesTab_;
            const bool selectingConsole = selectConsoleTab_;
            const ImGuiTabItemFlags messagesFlags = selectingMessages
                ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem("Messages", nullptr, messagesFlags))
            {
                if (!selectingConsole) consoleTabSelected_ = false;
                ImGui::BeginChild("MessageLines", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None);
                for (const std::string &message : messages_)
                    ImGui::TextUnformatted(message.c_str());
                if (ImGui::GetScrollY() >= ImGui::GetScrollMaxY())
                    ImGui::SetScrollHereY(1.0f);
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            const ImGuiTabItemFlags consoleFlags = selectingConsole
                ? ImGuiTabItemFlags_SetSelected : ImGuiTabItemFlags_None;
            if (ImGui::BeginTabItem("Console", nullptr, consoleFlags))
            {
                if (!selectingMessages) consoleTabSelected_ = true;
                DrawConsole();
                ImGui::EndTabItem();
            }
            selectMessagesTab_ = false;
            selectConsoleTab_ = false;
            ImGui::EndTabBar();
        }
    }
    ImGui::End();

    if (showProblems_)
    {
        ImGui::SetNextWindowSize(ImVec2(480.0f, 260.0f), ImGuiCond_FirstUseEver);
        if (ImGui::Begin("Map check", &showProblems_, ImGuiWindowFlags_NoDocking))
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
    if (!ImGui::BeginPopupModal("Select game folder", &open,
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking)) return;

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
            Post("Game folder: " + candidate.directory.string() + " (" + candidate.label + ")");
            SetStartDirectory(candidate.directory);
            // Thumbnails already queued for this frame still use the old textures.
            clearTexturesNextFrame_ = true;
        } else Post(error.empty() ? std::string("Could not load game data") : error);
        ImGui::CloseCurrentPopup();
    }
    ImGui::EndPopup();
}

void EditorUi::DrawDialogs()
{
    DrawDataPrompt();
    DrawGameFolderPicker();
    if (openUnsavedPopup_)
    {
        ImGui::OpenPopup("Unsaved changes");
        openUnsavedPopup_ = false;
    }
    if (ImGui::BeginPopupModal("Unsaved changes", nullptr,
        ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking))
    {
        ImGui::TextUnformatted("The map has unsaved changes.");
        if (ImGui::Button("Save"))
        {
            DoSave();
            if (!doc_.IsDirty())
            {
                const Pending action = pending_;
                pending_ = Pending::None;
                ImGui::CloseCurrentPopup();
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
    if (ImGui::BeginPopupModal("File", &open, ImGuiWindowFlags_NoDocking))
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
            else DoOpen(path);
            open = false;
        }
        if (!open) ImGui::CloseCurrentPopup();
        ImGui::EndPopup();
    }
}
