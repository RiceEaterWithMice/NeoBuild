#pragma once

#include "EditorDataDiscovery.h"
#include "EditorDocument.h"

#include <Systems/BuildConsole.h>
#include <imgui.h>

#include <array>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

// Dear ImGui front end for EditorDocument. It issues ImGui calls only; window,
// GL context and event handling belong to the host (EditorMain.cpp), so the
// same code runs under the null ImGui backend in tests.
class EditorUi
{
public:
    enum class Tool { Select, DrawSector, AddSprite, PlayerStart };

    // Uploads RGBA8 pixels and returns an opaque texture handle (0 = failure).
    using TextureUploader = std::function<std::uint64_t(const std::uint8_t *rgba, int width, int height)>;
    using TextureReleaser = std::function<void(std::uint64_t handle)>;
    using GameStartCallback = std::function<bool(const std::filesystem::path &, std::string *)>;
    using GameStopCallback = std::function<void()>;
    using GamePlayFromHereCallback = std::function<bool(std::string *)>;

    explicit EditorUi(EditorDocument &document);
    ~EditorUi();

    EditorUi(const EditorUi &) = delete;
    EditorUi &operator=(const EditorUi &) = delete;

    void SetTextureCallbacks(TextureUploader upload, TextureReleaser release);
    void SetGameCallbacks(GameStartCallback start, GameStopCallback stop,
                          GamePlayFromHereCallback playFromHere);
    void SetGameManifestPath(const std::filesystem::path &path);
    bool LoadGameModule();
    std::string GetGameManifestPath() const;
    void SetGameState(bool active, const std::string &status);
    void LoadSettings(const std::string &settings);
    std::string SaveSettings() const;
    void SetProjectDirectory(const std::filesystem::path &directory);
    bool IsGameViewportVisible() const noexcept { return gameViewportVisible_; }
    bool IsGamePaused() const noexcept { return gamePaused_; }
    static bool ShouldPauseGameAudio(bool gameViewportVisible, bool gamePaused) noexcept
    {
        return !gameViewportVisible || gamePaused;
    }
    bool WantsGameInput() const noexcept
    {
        return gameViewportVisible_ && (gameViewportHovered_ || gameViewportFocused_) &&
            !ImGui::GetIO().WantTextInput && !IsConsoleOpen();
    }
    const std::array<float, 4> &GetGameViewportBounds() const noexcept
    {
        return gameViewportBounds_;
    }
    // Call between ImGui::NewFrame() and ImGui::Render().
    void Draw();

    bool WantsQuit() const noexcept { return quitConfirmed_; }
    void RequestQuit();
    void SetStartDirectory(const std::filesystem::path &directory);
    void SetRecentItemsFile(const std::filesystem::path &file);
    void RememberRecentItem(const std::filesystem::path &path);
    bool SimulatesWorld() const noexcept { return simulateWorld_; }
    void Post(const std::string &message);
    void SetConsole(BuildConsole *console);
    void SetAdditionalConsole(BuildConsole *console);
    void ToggleConsole() noexcept;
    bool IsConsoleOpen() const noexcept { return showOutput_ && consoleTabSelected_; }
    void SetThreeDMode(bool enabled);
    bool IsThreeDMode() const noexcept { return threeDMode_; }
    const BuildCamera &GetThreeDCamera() const noexcept { return editorCamera3D_; }
    const std::array<float, 4> &GetThreeDViewportBounds() const noexcept { return threeDViewportBounds_; }

    // Game data selection. The scanner lists candidate folders and the loader
    // applies one; both are supplied by the host so the UI stays free of file
    // and engine plumbing.
    using DataScanner = std::function<std::vector<EditorDataCandidate>()>;
    using DataLoader = std::function<bool(const EditorDataCandidate &, std::string *)>;
    void SetDataCallbacks(DataScanner scanner, DataLoader loader);
    // Opens the lettered selection prompt (A, B, C...) for the given folders.
    void PromptForData(std::vector<EditorDataCandidate> candidates);

    // Exposed so the host can show it in a title bar and tests can inspect it.
    Tool GetTool() const noexcept { return tool_; }
    void SetTool(Tool tool);
    void ClearTextures();
    // Centers and zooms the view on the whole map at the next frame.
    void FitView() noexcept
    {
        if (threeDMode_)
            threeDViewInitialized_ = false;
        else
            fitRequested_ = true;
    }
    const std::string &GetTitle() const noexcept { return windowTitle_; }

private:
    enum class Pending { None, New, Open, OpenRecent, Quit };
    enum class DialogMode { None, Open, SaveAs };

    void DrawMenuBar();
    void DrawViewport();
    bool DrawFloatingToolbar(ImVec2 origin, ImVec2 size);
    void DrawSettings();
    void TryAutosave();
    void DrawGameViewport();
    void DrawInspector();
    void DrawTileBrowser();
    void DrawActorsWindow();
    void DrawMessages();
    void DrawConsole();
    std::vector<BuildConsoleCommand> GetConsoleCommands() const;
    void ExecuteConsoleCommand(const std::string &command);
    void DrawGameFolderPicker();
    void DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    void HandleThreeDViewportInput(ImVec2 origin, ImVec2 size, bool hovered);
    void DrawThreeDSelection(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    std::int32_t PickThreeDSprite(ImVec2 mouse, ImVec2 origin, ImVec2 size,
                                  double &viewDepth) const;
    void InitializeThreeDView();
    void UpdateThreeDViewAspect(double aspect);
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
    void OpenRecentItem(const std::filesystem::path &path);
    void LoadRecentItems();
    void SaveRecentItems() const;
    void AddRecentItem(const std::filesystem::path &path);
    void PlaceDroppedTile(int tile, ImVec2 origin, ImVec2 size);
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
    double cameraMoveSpeed_ = 8192.0;
    double cameraZoomSpeed_ = 1.0;
    bool autosaveEnabled_ = true;
    int autosaveIntervalMinutes_ = 5;
    std::string autosaveFolder_ = "Autosaves";
    std::filesystem::path projectDirectory_;
    std::chrono::steady_clock::time_point lastAutosave_ = std::chrono::steady_clock::now();
    bool snap_ = true;
    bool showGrid_ = true;
    bool showSprites_ = true;
    bool showTiles_ = true;
    bool showInspector_ = true;
    bool showOutput_ = true;
    bool showActorsWindow_ = false;
    bool showSettings_ = false;
    bool selectMapTab_ = true;
    bool selectGameTab_ = false;
    bool gameTabSelected_ = false;
    bool gameActive_ = false;
    bool gamePaused_ = false;
    bool gameViewportVisible_ = false;
    bool gameViewportHovered_ = false;
    bool gameViewportFocused_ = false;
    std::array<char, 1024> gameManifestPath_{};
    std::array<float, 4> gameViewportBounds_{ 0.0f, 0.0f, 0.0f, 0.0f };
    std::string gameStatus_;
    GameStartCallback startGame_;
    GameStopCallback stopGame_;
    GamePlayFromHereCallback playFromHere_;
    bool simulateWorld_ = true;
    std::int32_t selectedActorSprite_ = -1;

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
    bool showEmptyTiles_ = true;
    int playerAngle_ = 0;

    bool threeDMode_ = false;
    bool threeDViewInitialized_ = false;
    BuildCamera editorCamera3D_{};
    bool cameraClipSettingsLoaded_ = false;
    double threeDGridZ_ = 0.0;
    double threeDGridMinimumX_ = 0.0;
    double threeDGridMaximumX_ = 0.0;
    double threeDGridMinimumY_ = 0.0;
    double threeDGridMaximumY_ = 0.0;
    double threeDViewAspect_ = 0.0;
    double threeDZoomStep_ = 8192.0;
    std::array<float, 4> threeDViewportBounds_{ 0.0f, 0.0f, 0.0f, 0.0f };
    int threeDGizmoOperation_ = 0;
    bool gizmoEditStarted_ = false;

    BuildConsole *console_ = nullptr;
    BuildConsole *additionalConsole_ = nullptr;
    std::array<char, 512> consoleInput_{};
    std::vector<std::string> consoleHistory_;
    std::size_t consoleHistoryIndex_ = 0;
    std::vector<BuildConsoleEntry> consoleLogCache_;
    std::vector<char> consoleTextBuffer_;
    std::uint64_t consoleLogRevision_ = 0;
    std::uint64_t additionalConsoleLogRevision_ = 0;
    std::vector<std::string> registeredConsoleCommands_;
    bool consoleScrollToBottom_ = true;
    bool focusConsoleInput_ = false;
    bool consoleTabSelected_ = false;
    bool selectConsoleTab_ = false;
    bool selectMessagesTab_ = false;

    std::uint32_t lastEditedItem_ = 0;

    Pending pending_ = Pending::None;
    bool openUnsavedPopup_ = false;
    bool quitConfirmed_ = false;

    DialogMode dialogMode_ = DialogMode::None;
    bool openDialogPopup_ = false;
    std::filesystem::path dialogDirectory_;
    std::string dialogName_;
    std::filesystem::path recentItemsFile_;
    std::filesystem::path pendingOpenPath_;
    std::vector<std::filesystem::path> recentItems_;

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
