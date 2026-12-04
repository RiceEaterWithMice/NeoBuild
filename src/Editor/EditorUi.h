/**
 * @file EditorUi.h
 * @brief Defines the ImGui editor interface and its interaction with the map document.
 */
#pragma once

#include "EditorDataDiscovery.h"
#include "EditorDocument.h"

#include <Systems/BuildConsole.h>
#include <imgui.h>

#include <array>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

// Dear ImGui front end for EditorDocument. It issues ImGui calls only; window,
// GL context and event handling belong to the host (EditorMain.cpp), so the
// same code runs under the null ImGui backend in tests.
/**
 * @brief Owns the editor panels, menu actions, file dialogs and input handling for the current map.
 */

class EditorUi
{
public:
    /**
     * @brief Selects the active map tool: selection, sector drawing, sprite placement or player start.
     */

    enum class Tool { Select, DrawSector, AddSprite, PlayerStart };

    // Uploads RGBA8 pixels and returns an opaque texture handle (0 = failure).
    using TextureUploader = std::function<std::uint64_t(const std::uint8_t *rgba, int width, int height)>;
    using TextureReleaser = std::function<void(std::uint64_t handle)>;

    explicit EditorUi(EditorDocument &document);
    ~EditorUi();

    EditorUi(const EditorUi &) = delete;
    EditorUi &operator=(const EditorUi &) = delete;

    void SetTextureCallbacks(TextureUploader upload, TextureReleaser release);
    // Call between ImGui::NewFrame() and ImGui::Render().
    /**
     * @brief Draws the editor panels and processes the user's map editing actions.
     */

    void Draw();

    bool WantsQuit() const noexcept { return quitConfirmed_; }
    /**
     * @brief Opens the editor's quit confirmation flow.
     */

    void RequestQuit();
    /**
     * @brief Sets the folder used as the starting location for file dialogs.
     */

    void SetStartDirectory(const std::filesystem::path &directory);
    /**
     * @brief Adds a message to the editor output panel and forwards it to the engine console.
     */

    void Post(const std::string &message);
    /**
     * @brief Connects the editor console panel to the engine command service.
     */

    void SetConsole(BuildConsole *console);
    /**
     * @brief Switches the map viewport between the 2D editor and the 3D whole-map view.
     */

    void SetThreeDMode(bool enabled);
    bool IsThreeDMode() const noexcept { return threeDMode_; }
    const BuildCamera &GetThreeDCamera() const noexcept { return editorCamera3D_; }
    const std::array<float, 4> &GetThreeDViewportBounds() const noexcept { return threeDViewportBounds_; }

    // Game data selection. The scanner lists candidate folders and the loader
    // applies one; both are supplied by the host so the UI stays free of file
    // and engine plumbing.
    using DataScanner = std::function<std::vector<EditorDataCandidate>()>;
    using DataLoader = std::function<bool(const EditorDataCandidate &, std::string *)>;
    /**
     * @brief Sets the callbacks used to find and load game data folders.
     */

    void SetDataCallbacks(DataScanner scanner, DataLoader loader);
    // Opens the lettered selection prompt (A, B, C...) for the given folders.
    /**
     * @brief Opens the game data prompt with the folders found by the discovery search.
     */

    void PromptForData(std::vector<EditorDataCandidate> candidates);

    // Exposed so the host can show it in a title bar and tests can inspect it.
    Tool GetTool() const noexcept { return tool_; }
    /**
     * @brief Selects the tool used by the 2D map viewport.
     */

    void SetTool(Tool tool);
    void ClearTextures();
    // Centers and zooms the view on the whole map at the next frame.
    void FitView() noexcept { fitRequested_ = true; }
    const std::string &GetTitle() const noexcept { return windowTitle_; }

private:
    /**
     * @brief Lists editor actions that are completed after a confirmation or file dialog.
     */

    enum class Pending { None, New, Open, Quit };
    /**
     * @brief Selects whether the editor file dialog opens a map or saves one.
     */

    enum class DialogMode { None, Open, SaveAs };

    void DrawMenuBar();
    void DrawViewport();
    void DrawInspector();
    void DrawTileBrowser();
    void DrawMessages();
    void DrawConsole();
    void DrawGameFolderPicker();
    void DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    void HandleThreeDViewportInput(ImVec2 origin, ImVec2 size, bool hovered);
    void InitializeThreeDView();
    bool ProjectThreeDLine(double x1, double y1, double z1, double x2, double y2, double z2,
                           ImVec2 origin, ImVec2 size, ImVec2 &screenA,
                           ImVec2 &screenB) const noexcept;
    static int ConsoleInputCallback(ImGuiInputTextCallbackData *data);
    void BrowseConsoleHistory(int direction);
    void DrawDialogs();
    void DrawDataPrompt();
    void HandleShortcuts();

    void DrawGridAndGeometry(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    void HandleViewportInput(ImVec2 origin, ImVec2 size, bool hovered);
    void FinishSectorDraft();

    void SectorInspector();
    void WallInspector();
    void SpriteInspector();
    void CameraInspector();

    bool Commit(bool changed);
    void RunPending(Pending action);
    void RequestAction(Pending action);
    void DoSave();
    void DoSaveAs(const std::filesystem::path &path);
    void DoOpen(const std::filesystem::path &path);
    void UpdateTitle();

    // Coordinate transforms. Map y grows downward, like Build's own 2D mode.
    double ToMapX(float screenX, float originX, float width) const noexcept;
    double ToMapY(float screenY, float originY, float height) const noexcept;
    float ToScreenX(double mapX, float originX, float width) const noexcept;
    float ToScreenY(double mapY, float originY, float height) const noexcept;

    std::uint64_t ThumbnailFor(std::size_t tile);

    EditorDocument &doc_;
    TextureUploader upload_;
    TextureReleaser release_;
    std::map<std::size_t, std::uint64_t> thumbnails_;
    int uploadsThisFrame_ = 0;

    Tool tool_ = Tool::Select;
    double centerX_ = 0.0;
    double centerY_ = 0.0;
    double zoom_ = 0.05; // pixels per map unit
    int grid_ = 512;
    bool snap_ = true;
    bool showGrid_ = true;
    bool showSprites_ = true;
    bool showTiles_ = true;
    bool showInspector_ = true;
    bool showOutput_ = true;

    std::vector<EditorPoint> draft_;
    bool fitRequested_ = false;
    bool dragging_ = false;
    bool dragEditStarted_ = false;
    double dragStartX_ = 0.0;
    double dragStartY_ = 0.0;
    std::int32_t dragVertex_ = -1;
    std::int32_t dragSprite_ = -1;

    // Defaults used for new sectors and sprites.
    std::int32_t newCeilingZ_ = -16384;
    std::int32_t newFloorZ_ = 16384;
    int currentTile_ = 0;
    int tileColumns_ = 4;
    int tileFilter_ = 0;
    int tilePage_ = 0;
    int playerAngle_ = 0;

    bool threeDMode_ = false;
    bool threeDViewInitialized_ = false;
    BuildCamera editorCamera3D_{};
    double threeDGridZ_ = 0.0;
    std::array<float, 4> threeDViewportBounds_{ 0.0f, 0.0f, 0.0f, 0.0f };
    int threeDGizmoOperation_ = 0;
    bool gizmoEditStarted_ = false;

    BuildConsole *console_ = nullptr;
    std::array<char, 512> consoleInput_{};
    std::vector<std::string> consoleHistory_;
    std::size_t consoleHistoryIndex_ = 0;
    std::vector<BuildConsoleEntry> consoleLogCache_;
    std::uint64_t consoleLogRevision_ = 0;
    std::vector<std::string> registeredConsoleCommands_;
    bool consoleScrollToBottom_ = true;
    bool focusConsoleInput_ = false;

    std::uint32_t lastEditedItem_ = 0;

    Pending pending_ = Pending::None;
    bool openUnsavedPopup_ = false;
    bool quitConfirmed_ = false;

    DialogMode dialogMode_ = DialogMode::None;
    bool openDialogPopup_ = false;
    std::filesystem::path dialogDirectory_;
    std::string dialogName_;

    DataScanner dataScanner_;
    DataLoader dataLoader_;
    std::vector<EditorDataCandidate> dataCandidates_;
    bool openDataPopup_ = false;
    bool openGameFolderPopup_ = false;
    std::array<char, 1024> gameFolderPathBuffer_{};
    bool clearTexturesNextFrame_ = false;

    std::vector<std::string> messages_;
    std::vector<std::string> problems_;
    bool showProblems_ = false;
    std::string windowTitle_;
};
