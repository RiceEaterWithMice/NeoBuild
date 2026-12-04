/**
 * @file EditorUi.h
 * @brief Handles editor ui as part of the map editor.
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
 * @brief Provides the editor ui operations used by this part of NeoBuild.
 */
class EditorUi
{
public:
    /**
     * @brief Lists the values used for tool.
     */
    enum class Tool { Select, DrawSector, AddSprite, PlayerStart };

    // Uploads RGBA8 pixels and returns an opaque texture handle (0 = failure).
    using TextureUploader = std::function<std::uint64_t(const std::uint8_t *rgba, int width, int height)>;
    using TextureReleaser = std::function<void(std::uint64_t handle)>;

    /**
     * @brief Creates this object and sets up its initial state.
     * @param document The document value used by this operation.
     */
    explicit EditorUi(EditorDocument &document);
    /**
     * @brief Releases the resources owned by this object.
     */
    ~EditorUi();

    /**
     * @brief Creates this object and sets up its initial state.
     */
    EditorUi(const EditorUi &) = delete;
    EditorUi &operator=(const EditorUi &) = delete;

    /**
     * @brief Sets the texture callbacks to the value supplied by the caller.
     * @param upload The upload value used by this operation.
     * @param release The release value used by this operation.
     */
    void SetTextureCallbacks(TextureUploader upload, TextureReleaser release);
    // Call between ImGui::NewFrame() and ImGui::Render().
    /**
     * @brief Handles draw for this object.
     */
    void Draw();

    /**
     * @brief Handles wants quit for this object.
     * @return true when the operation succeeds; otherwise false.
     */
    bool WantsQuit() const noexcept { return quitConfirmed_; }
    /**
     * @brief Handles request quit for this object.
     */
    void RequestQuit();
    /**
     * @brief Sets the start directory to the value supplied by the caller.
     * @param directory The directory value used by this operation.
     */
    void SetStartDirectory(const std::filesystem::path &directory);
    /**
     * @brief Handles post for this object.
     * @param message The message value used by this operation.
     */
    void Post(const std::string &message);
    /**
     * @brief Sets the console to the value supplied by the caller.
     * @param console The console value used by this operation.
     */
    void SetConsole(BuildConsole *console);
    /**
     * @brief Sets the three d mode to the value supplied by the caller.
     * @param enabled The enabled value used by this operation.
     */
    void SetThreeDMode(bool enabled);
    /**
     * @brief Checks whether three d mode is true.
     * @return true when the condition is met; otherwise false.
     */
    bool IsThreeDMode() const noexcept { return threeDMode_; }
    /**
     * @brief Returns the current three d camera.
     * @return Reference to the current three d camera.
     */
    const BuildCamera &GetThreeDCamera() const noexcept { return editorCamera3D_; }
    /**
     * @brief Returns the current three d viewport bounds.
     * @return Reference to the current three d viewport bounds.
     */
    const std::array<float, 4> &GetThreeDViewportBounds() const noexcept { return threeDViewportBounds_; }

    // Game data selection. The scanner lists candidate folders and the loader
    // applies one; both are supplied by the host so the UI stays free of file
    // and engine plumbing.
    using DataScanner = std::function<std::vector<EditorDataCandidate>()>;
    using DataLoader = std::function<bool(const EditorDataCandidate &, std::string *)>;
    /**
     * @brief Sets the data callbacks to the value supplied by the caller.
     * @param scanner The scanner value used by this operation.
     * @param loader The loader value used by this operation.
     */
    void SetDataCallbacks(DataScanner scanner, DataLoader loader);
    // Opens the lettered selection prompt (A, B, C...) for the given folders.
    /**
     * @brief Handles prompt for data for this object.
     * @param candidates The candidates value used by this operation.
     */
    void PromptForData(std::vector<EditorDataCandidate> candidates);

    // Exposed so the host can show it in a title bar and tests can inspect it.
    /**
     * @brief Returns the current tool.
     * @return The tool value.
     */
    Tool GetTool() const noexcept { return tool_; }
    /**
     * @brief Sets the tool to the value supplied by the caller.
     * @param tool The tool value used by this operation.
     */
    void SetTool(Tool tool);
    /**
     * @brief Clears textures and removes its previous state.
     */
    void ClearTextures();
    // Centers and zooms the view on the whole map at the next frame.
    /**
     * @brief Handles fit view for this object.
     */
    void FitView() noexcept { fitRequested_ = true; }
    /**
     * @brief Returns the current title.
     * @return Reference to the current title.
     */
    const std::string &GetTitle() const noexcept { return windowTitle_; }

private:
    /**
     * @brief Lists the values used for pending.
     */
    enum class Pending { None, New, Open, Quit };
    /**
     * @brief Lists the values used for dialog mode.
     */
    enum class DialogMode { None, Open, SaveAs };

    /**
     * @brief Draws menu bar using the supplied position and size.
     */
    void DrawMenuBar();
    /**
     * @brief Draws viewport using the supplied position and size.
     */
    void DrawViewport();
    /**
     * @brief Draws inspector using the supplied position and size.
     */
    void DrawInspector();
    /**
     * @brief Draws tile browser using the supplied position and size.
     */
    void DrawTileBrowser();
    /**
     * @brief Draws messages using the supplied position and size.
     */
    void DrawMessages();
    /**
     * @brief Draws console using the supplied position and size.
     */
    void DrawConsole();
    /**
     * @brief Draws game folder picker using the supplied position and size.
     */
    void DrawGameFolderPicker();
    /**
     * @brief Draws three d grid using the supplied position and size.
     * @param drawList The draw list value used by this operation.
     * @param origin Top-left corner of the viewport in screen coordinates.
     * @param size Width and height of the viewport.
     */
    void DrawThreeDGrid(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    /**
     * @brief Handles the supplied three d viewport input event.
     * @param origin Top-left corner of the viewport in screen coordinates.
     * @param size Width and height of the viewport.
     * @param hovered The hovered value used by this operation.
     */
    void HandleThreeDViewportInput(ImVec2 origin, ImVec2 size, bool hovered);
    /**
     * @brief Handles initialize three d view for this object.
     */
    void InitializeThreeDView();
    /**
     * @brief Handles project three d line for this object.
     * @param x1 The x1 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param z1 The z1 value used by this operation.
     * @param x2 The x2 value used by this operation.
     * @param y2 The y2 value used by this operation.
     * @param z2 The z2 value used by this operation.
     * @param origin Top-left corner of the viewport in screen coordinates.
     * @param size Width and height of the viewport.
     * @param screenA The screen a value used by this operation.
     * @param screenB The screen b value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool ProjectThreeDLine(double x1, double y1, double z1, double x2, double y2, double z2,
                           ImVec2 origin, ImVec2 size, ImVec2 &screenA,
                           ImVec2 &screenB) const noexcept;
    /**
     * @brief Handles console input callback for this object.
     * @param data Data buffer used by this operation.
     * @return The console input callback value.
     */
    static int ConsoleInputCallback(ImGuiInputTextCallbackData *data);
    /**
     * @brief Handles browse console history for this object.
     * @param direction The direction value used by this operation.
     */
    void BrowseConsoleHistory(int direction);
    /**
     * @brief Draws dialogs using the supplied position and size.
     */
    void DrawDialogs();
    /**
     * @brief Draws data prompt using the supplied position and size.
     */
    void DrawDataPrompt();
    /**
     * @brief Handles the supplied shortcuts event.
     */
    void HandleShortcuts();

    /**
     * @brief Draws grid and geometry using the supplied position and size.
     * @param drawList The draw list value used by this operation.
     * @param origin Top-left corner of the viewport in screen coordinates.
     * @param size Width and height of the viewport.
     */
    void DrawGridAndGeometry(ImDrawList *drawList, ImVec2 origin, ImVec2 size);
    /**
     * @brief Handles the supplied viewport input event.
     * @param origin Top-left corner of the viewport in screen coordinates.
     * @param size Width and height of the viewport.
     * @param hovered The hovered value used by this operation.
     */
    void HandleViewportInput(ImVec2 origin, ImVec2 size, bool hovered);
    /**
     * @brief Handles finish sector draft for this object.
     */
    void FinishSectorDraft();

    /**
     * @brief Handles sector inspector for this object.
     */
    void SectorInspector();
    /**
     * @brief Handles wall inspector for this object.
     */
    void WallInspector();
    /**
     * @brief Handles sprite inspector for this object.
     */
    void SpriteInspector();
    /**
     * @brief Handles camera inspector for this object.
     */
    void CameraInspector();

    /**
     * @brief Handles commit for this object.
     * @param changed The changed value used by this operation.
     * @return true when the operation succeeds; otherwise false.
     */
    bool Commit(bool changed);
    /**
     * @brief Handles run pending for this object.
     * @param action The action value used by this operation.
     */
    void RunPending(Pending action);
    /**
     * @brief Handles request action for this object.
     * @param action The action value used by this operation.
     */
    void RequestAction(Pending action);
    /**
     * @brief Handles do save for this object.
     */
    void DoSave();
    /**
     * @brief Handles do save as for this object.
     * @param path File path used for this operation.
     */
    void DoSaveAs(const std::filesystem::path &path);
    /**
     * @brief Handles do open for this object.
     * @param path File path used for this operation.
     */
    void DoOpen(const std::filesystem::path &path);
    /**
     * @brief Updates title using the elapsed time.
     */
    void UpdateTitle();

    // Coordinate transforms. Map y grows downward, like Build's own 2D mode.
    /**
     * @brief Handles to map x for this object.
     * @param screenX The screen x value used by this operation.
     * @param originX The origin x value used by this operation.
     * @param width Width in pixels.
     * @return The to map x value.
     */
    double ToMapX(float screenX, float originX, float width) const noexcept;
    /**
     * @brief Handles to map y for this object.
     * @param screenY The screen y value used by this operation.
     * @param originY The origin y value used by this operation.
     * @param height Height in pixels.
     * @return The to map y value.
     */
    double ToMapY(float screenY, float originY, float height) const noexcept;
    /**
     * @brief Handles to screen x for this object.
     * @param mapX The map x value used by this operation.
     * @param originX The origin x value used by this operation.
     * @param width Width in pixels.
     * @return The to screen x value.
     */
    float ToScreenX(double mapX, float originX, float width) const noexcept;
    /**
     * @brief Handles to screen y for this object.
     * @param mapY The map y value used by this operation.
     * @param originY The origin y value used by this operation.
     * @param height Height in pixels.
     * @return The to screen y value.
     */
    float ToScreenY(double mapY, float originY, float height) const noexcept;

    /**
     * @brief Handles thumbnail for for this object.
     * @param tile ART tile index to draw or inspect.
     * @return The thumbnail for value.
     */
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
