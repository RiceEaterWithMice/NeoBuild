/**
 * @file EDITOR.CPP
 * @brief Handles editor for the shared engine.
 */
/*
=================================================
BuildX Editor for Duke Nukem 3D
/**
 * @brief Handles copyright for this part of the project.
 * @param C The c value used by this operation.
 * @return The copyright value.
 */
Copyright (C) 2026 Justin Marshall

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program. If not, see <https://www.gnu.org/licenses/>.
=================================================
*/

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <algorithm>
#include <array>
#include <string>
#include <vector>
#include <unordered_map>
#include <set>
#include <utility>
#include <cwchar>

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "gdiplus.lib")

#include "BUILD.H"

#define min(a,b) ((a) < (b) ? (a) : (b))
#define max(a,b) ((a) > (b) ? (a) : (b))

// Build.cpp currently declares these but does not provide game/editor-specific bodies.
extern "C" { long lockclock = 0; }
/**
 * @brief Handles _faketimerhandler for this part of the project.
 */
void _faketimerhandler(void) {}

// -----------------------------------------------------------------------------
// IDs and constants.
// -----------------------------------------------------------------------------
/**
 * @brief Groups the ids helpers used by this file.
 */
namespace ids
{
    enum : int
    {
        TIMER_RENDER = 1,
        TIMER_2D_REFRESH = 2,
        ID_TAB = 100,
        ID_VIEW2D = 101,
        ID_HOST3D = 102,
        ID_TILEART = 103,
        ID_GRPEDIT = 104,
        ID_TEXTUREBAR = 105,
        ID_INSPECTOR = 106,

        ID_INSP_TILE_EDIT = 1100,
        ID_INSP_SHADE_EDIT,
        ID_INSP_PAL_EDIT,
        ID_INSP_VIS_EDIT,
        ID_INSP_LOTAG_EDIT,
        ID_INSP_HITAG_EDIT,
        ID_INSP_X_EDIT,
        ID_INSP_Y_EDIT,
        ID_INSP_Z_EDIT,
        ID_INSP_USE_TILE,
        ID_INSP_APPLY,
        ID_INSP_REFRESH,

        ID_ART_TILE_EDIT = 1300,
        ID_ART_USE_SELECTED,
        ID_ART_IMPORT_PNG,
        ID_ART_EXPORT_PNG,
        ID_ART_SAVE_ART,
        ID_ART_RELOAD_GRP_PALETTE,

        ID_GRP_LIST = 1400,
        ID_GRP_SELECT_GRP,
        ID_GRP_EXPORT_PATH_EDIT,
        ID_GRP_CHANGE_EXPORT_PATH,
        ID_GRP_EXTRACT_SELECTED,
        ID_GRP_EXTRACT_ALL,
        ID_GRP_IMPORT_FILES,
        ID_GRP_REFRESH,

        ID_CTX_MOVE_CAMERA_HERE = 1500,
        ID_CTX_PLACE_START_HERE,
        ID_CTX_ADD_POINT_HERE,

        M_FILE_NEW = 40001,
        M_FILE_OPEN,
        M_FILE_OPEN_GRP,
        M_FILE_SAVE,
        M_FILE_SAVE_AS,
        M_FILE_RUN_MAP,
        M_FILE_EXIT,

        M_VIEW_2D,
        M_VIEW_3D,
        M_VIEW_TILE_ART,
        M_VIEW_GRPEDIT,
        M_VIEW_ZOOM_IN,
        M_VIEW_ZOOM_OUT,
        M_VIEW_GRID,
        M_VIEW_GRID_LOCK,
        M_VIEW_SHOW_TAGS,

        M_EDIT_BEGIN_DRAW,
        M_EDIT_CLOSE_DRAW,
        M_EDIT_CANCEL_DRAW,
        M_EDIT_INSERT_POINT,
        M_EDIT_INSERT_SPRITE,
        M_EDIT_DELETE,
        M_EDIT_COPY_PROPS,
        M_EDIT_PASTE_PROPS,
        M_EDIT_APPLY_TEXTURE,
        M_EDIT_PROPERTIES,

        M_TOOLS_RELINK,
        M_TOOLS_SET_START,
        M_TOOLS_TOGGLE_BLOCKING,
        M_TOOLS_TOGGLE_ONEWAY,
        M_TOOLS_TOGGLE_MASKED,
        M_TOOLS_TOGGLE_TRANSLUCENT,
        M_TOOLS_TOGGLE_PARALLAX,
        M_TOOLS_SHADE_UP,
        M_TOOLS_SHADE_DOWN,
        M_TOOLS_Z_UP,
        M_TOOLS_Z_DOWN,
        M_TEXTURE_GOTO,
        M_TEXTURE_TOGGLE_SIZE,
        M_HELP_KEYS,
    };
}

static constexpr int TEXTURE_BAR_DEFAULT_HEIGHT = 138;
static constexpr int TEXTURE_BAR_EXPANDED_HEIGHT = 312;
static constexpr int TEXTURE_BAR_MIN_HEIGHT = 48;
static constexpr int TEXTURE_BAR_HEIGHT = TEXTURE_BAR_DEFAULT_HEIGHT; // Kept for default creation size.
static constexpr int TAB_MARGIN = 4;
static constexpr int TILE_CELL = 72;
static constexpr int TILE_PREVIEW = 56;
static constexpr int BUILD_ANG_MAX = 2048;

// Original searchstat meanings retained where useful.
/**
 * @brief Lists the values used for search stat.
 */
enum SearchStat : int
{
    SS_NONE = -1,
    SS_WALL = 0,
    SS_CEILING = 1,
    SS_FLOOR = 2,
    SS_SPRITE = 3,
    SS_MASKED_WALL = 4,
};

/**
 * @brief Stores or manages the selection data used by this part of the project.
 */
struct Selection
{
    int stat = SS_NONE;
    short sector = -1;
    short wall = -1;       // Also stores sprite index for SS_SPRITE, matching old editor searchwall.
    bool valid() const { return stat >= 0; }
    void clear() { stat = SS_NONE; sector = -1; wall = -1; }
};

/**
 * @brief Stores or manages the copied props data used by this part of the project.
 */
struct CopiedProps
{
    bool valid = false;
    int stat = SS_NONE;
    short picnum = 0;
    short cstat = 0;
    short lotag = 0, hitag = 0, extra = -1;
    signed char shade = 0;
    char pal = 0;
    char visibility = 0;
    unsigned char xrepeat = 8, yrepeat = 8;
    char xpanning = 0, ypanning = 0;
};

/**
 * @brief Stores or manages the camera state data used by this part of the project.
 */
struct CameraState
{
    long x = 32768;
    long y = 32768;
    long z = 0;
    long horiz = 100;
    short ang = 1536;
    short sect = -1;
};

/**
 * @brief Stores or manages the tile override data used by this part of the project.
 */
struct TileOverride
{
    std::vector<unsigned char> pixels; // BUILD/ART column-major 8-bit palette indexes.
    short w = 0;
    short h = 0;
    long picanmValue = 0;
    bool dirty = false;
};

/**
 * @brief Stores or manages the app state data used by this part of the project.
 */
struct AppState
{
    HINSTANCE inst = nullptr;
    HWND main = nullptr;
    HWND tab = nullptr;
    HWND view2d = nullptr;
    HWND host3d = nullptr;
    HWND tileArt = nullptr;
    HWND grpEdit = nullptr;
    HWND textureBar = nullptr;
    HWND inspector = nullptr;
    HWND inspSelectionGroup = nullptr;
    HWND inspSurfaceGroup = nullptr;
    HWND inspPositionGroup = nullptr;
    HWND inspSectorGroup = nullptr;
    HWND inspTitle = nullptr;
    HWND inspSurfaceTitle = nullptr;
    HWND inspTileEdit = nullptr;
    HWND inspShadeEdit = nullptr;
    HWND inspPalEdit = nullptr;
    HWND inspXEdit = nullptr;
    HWND inspYEdit = nullptr;
    HWND inspZEdit = nullptr;
    HWND inspSectorTitle = nullptr;
    HWND inspVisEdit = nullptr;
    HWND inspLotagEdit = nullptr;
    HWND inspHitagEdit = nullptr;
    HWND inspUseTileButton = nullptr;
    HWND inspApplyButton = nullptr;
    HWND inspRefreshButton = nullptr;
    HWND artTileEdit = nullptr;
    HWND artUseSelectedButton = nullptr;
    HWND artImportButton = nullptr;
    HWND artExportButton = nullptr;
    HWND artSaveButton = nullptr;
    HWND artPaletteButton = nullptr;
    HWND artStatusLabel = nullptr;
    HWND grpPathLabel = nullptr;
    HWND grpList = nullptr;
    HWND grpSelectButton = nullptr;
    HWND grpExportPathEdit = nullptr;
    HWND grpChangeExportPathButton = nullptr;
    HWND grpExtractButton = nullptr;
    HWND grpExtractAllButton = nullptr;
    HWND grpImportButton = nullptr;
    HWND grpRefreshButton = nullptr;
    HFONT inspFont = nullptr;
    HFONT inspBoldFont = nullptr;
    HWND engine = nullptr;
    WNDPROC oldEngineProc = nullptr;
    WNDPROC oldTabProc = nullptr;

    bool engineCreated = false;
    bool running = true;
    bool dirty = false;
    bool artDirty = false;
    bool showTags = true;
    bool gridLock = true;
    int grid = 3;
    int activeTab = 0; // 0 = 2D, 1 = 3D, 2 = tile art, 3 = GRP edit.

    std::string boardPath = "newboard.map";
    std::string dukeGrpPath;
    std::string grpEditPath;
    std::string grpExportPath;
    bool boardFromGrp = false;
    std::string boardGrpPath;
    std::string boardGrpEntry;
    std::string status = "Ready.";

    CameraState cam;
    long startx = 32768, starty = 32768, startz = 0;
    short startang = 1536, startsect = -1;

    long viewX = 32768;
    long viewY = 32768;
    long zoom = 768;

    Selection sel;
    CopiedProps clip;

    short selectedTile = 0;
    int tileScroll = 0;
    std::vector<short> tileList;
    std::unordered_map<int, TileOverride> tileOverrides;
    bool textureBarExpanded = false;

    bool keys[256] = {};
    bool panning2D = false;
    bool panning2DMoved = false;
    bool draggingPoint = false;
    bool draggingSprite = false;
    bool orbit3D = false;
    bool dragPointMoved = false;
    bool dragSpriteMoved = false;
    bool dragDirtySet = false;
    bool pending2DInvalidate = false;
    bool inspectorUpdating = false;
    DWORD last2DInvalidateTick = 0;
    POINT lastMouse = {};
    POINT rightClickStart = {};
    POINT rightClickMap = {};
    short dragPointWall = -1;
    short dragSprite = -1;
    long dragOldX = 0, dragOldY = 0;

    bool drawingSector = false;
    std::vector<POINT> drawPts; // map coordinates in x/y.
    POINT lastMapMouse = { 0, 0 };

    LARGE_INTEGER freq = {};
    LARGE_INTEGER lastTick = {};
    ULONG_PTR gdiplusToken = 0;
};

static AppState g;

// -----------------------------------------------------------------------------
// Dark theme helpers.
// -----------------------------------------------------------------------------
/**
 * @brief Groups the theme helpers used by this file.
 */
namespace theme
{
    static const COLORREF WindowBg = RGB(18, 18, 22);
    static const COLORREF PanelBg = RGB(28, 29, 34);
    static const COLORREF CardBg = RGB(34, 36, 42);
    static const COLORREF HeaderBg = RGB(45, 49, 58);
    static const COLORREF EditBg = RGB(22, 23, 27);
    static const COLORREF ButtonBg = RGB(48, 51, 60);
    static const COLORREF ButtonHotBg = RGB(58, 62, 72);
    static const COLORREF Border = RGB(74, 78, 88);
    static const COLORREF Text = RGB(235, 237, 242);
    static const COLORREF MutedText = RGB(168, 174, 184);
    static const COLORREF Accent = RGB(255, 210, 96);
}

static HBRUSH gThemeWindowBrush = nullptr;
static HBRUSH gThemePanelBrush = nullptr;
static HBRUSH gThemeCardBrush = nullptr;
static HBRUSH gThemeHeaderBrush = nullptr;
static HBRUSH gThemeEditBrush = nullptr;
static HBRUSH gThemeButtonBrush = nullptr;

/**
 * @brief Handles theme window brush for this part of the project.
 * @return The theme window brush value.
 */
static HBRUSH themeWindowBrush() { if (!gThemeWindowBrush) gThemeWindowBrush = CreateSolidBrush(theme::WindowBg); return gThemeWindowBrush; }
/**
 * @brief Handles theme panel brush for this part of the project.
 * @return The theme panel brush value.
 */
static HBRUSH themePanelBrush() { if (!gThemePanelBrush) gThemePanelBrush = CreateSolidBrush(theme::PanelBg); return gThemePanelBrush; }
/**
 * @brief Handles theme card brush for this part of the project.
 * @return The theme card brush value.
 */
static HBRUSH themeCardBrush() { if (!gThemeCardBrush) gThemeCardBrush = CreateSolidBrush(theme::CardBg); return gThemeCardBrush; }
/**
 * @brief Handles theme header brush for this part of the project.
 * @return The theme header brush value.
 */
static HBRUSH themeHeaderBrush() { if (!gThemeHeaderBrush) gThemeHeaderBrush = CreateSolidBrush(theme::HeaderBg); return gThemeHeaderBrush; }
/**
 * @brief Handles theme edit brush for this part of the project.
 * @return The theme edit brush value.
 */
static HBRUSH themeEditBrush() { if (!gThemeEditBrush) gThemeEditBrush = CreateSolidBrush(theme::EditBg); return gThemeEditBrush; }
/**
 * @brief Handles theme button brush for this part of the project.
 * @return The theme button brush value.
 */
static HBRUSH themeButtonBrush() { if (!gThemeButtonBrush) gThemeButtonBrush = CreateSolidBrush(theme::ButtonBg); return gThemeButtonBrush; }

/**
 * @brief Handles release theme brushes for this part of the project.
 */
static void releaseThemeBrushes()
{
    if (gThemeWindowBrush) { DeleteObject(gThemeWindowBrush); gThemeWindowBrush = nullptr; }
    if (gThemePanelBrush) { DeleteObject(gThemePanelBrush); gThemePanelBrush = nullptr; }
    if (gThemeCardBrush) { DeleteObject(gThemeCardBrush); gThemeCardBrush = nullptr; }
    if (gThemeHeaderBrush) { DeleteObject(gThemeHeaderBrush); gThemeHeaderBrush = nullptr; }
    if (gThemeEditBrush) { DeleteObject(gThemeEditBrush); gThemeEditBrush = nullptr; }
    if (gThemeButtonBrush) { DeleteObject(gThemeButtonBrush); gThemeButtonBrush = nullptr; }
}

/**
 * @brief Handles fill rect color for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param rc The rc value used by this operation.
 * @param color The color value used by this operation.
 */
static void fillRectColor(HDC hdc, const RECT& rc, COLORREF color)
{
    HBRUSH b = CreateSolidBrush(color);
    /**
     * @brief Handles fill rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param b The b value used by this operation.
     * @return The fill rect value.
     */
    FillRect(hdc, &rc, b);
    /**
     * @brief Handles delete object for this part of the project.
     * @param b The b value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(b);
}

/**
 * @brief Handles draw rect frame for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param rc The rc value used by this operation.
 * @param color The color value used by this operation.
 */
static void drawRectFrame(HDC hdc, const RECT& rc, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HPEN oldPen = reinterpret_cast<HPEN>(SelectObject(hdc, pen));
    HBRUSH oldBrush = reinterpret_cast<HBRUSH>(SelectObject(hdc, GetStockObject(NULL_BRUSH)));
    /**
     * @brief Handles rectangle for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param right The right value used by this operation.
     * @param bottom The bottom value used by this operation.
     * @return The rectangle value.
     */
    Rectangle(hdc, rc.left, rc.top, rc.right, rc.bottom);
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldBrush The old brush value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldBrush);
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldPen The old pen value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldPen);
    /**
     * @brief Handles delete object for this part of the project.
     * @param pen The pen value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(pen);
}

/**
 * @brief Handles dark ctl color for this part of the project.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @return The dark ctl color value.
 */
static LRESULT darkCtlColor(UINT msg, WPARAM wp)
{
    HDC hdc = reinterpret_cast<HDC>(wp);
    switch (msg)
    {
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        /**
         * @brief Sets the text color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param Text The text value used by this operation.
         * @return The set text color value.
         */
        SetTextColor(hdc, theme::Text);
        /**
         * @brief Sets the bk color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param EditBg The edit bg value used by this operation.
         * @return The set bk color value.
         */
        SetBkColor(hdc, theme::EditBg);
        return reinterpret_cast<LRESULT>(themeEditBrush());
    case WM_CTLCOLORBTN:
        /**
         * @brief Sets the text color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param Text The text value used by this operation.
         * @return The set text color value.
         */
        SetTextColor(hdc, theme::Text);
        /**
         * @brief Sets the bk color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param ButtonBg The button bg value used by this operation.
         * @return The set bk color value.
         */
        SetBkColor(hdc, theme::ButtonBg);
        return reinterpret_cast<LRESULT>(themeButtonBrush());
    case WM_CTLCOLORSTATIC:
        /**
         * @brief Sets the text color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param MutedText The muted text value used by this operation.
         * @return The set text color value.
         */
        SetTextColor(hdc, theme::MutedText);
        /**
         * @brief Sets the bk mode to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param TRANSPARENT The transparent value used by this operation.
         * @return The set bk mode value.
         */
        SetBkMode(hdc, TRANSPARENT);
        return reinterpret_cast<LRESULT>(themePanelBrush());
    default:
        return reinterpret_cast<LRESULT>(themePanelBrush());
    }
}

/**
 * @brief Handles draw dark button for this part of the project.
 * @param dis The dis value used by this operation.
 */
static void drawDarkButton(const DRAWITEMSTRUCT* dis)
{
    if (!dis || !dis->hwndItem) return;

    RECT r = dis->rcItem;
    const bool pressed = (dis->itemState & ODS_SELECTED) != 0;
    const bool focus = (dis->itemState & ODS_FOCUS) != 0;
    const bool disabled = (dis->itemState & ODS_DISABLED) != 0;

    /**
     * @brief Handles fill rect color for this part of the project.
     * @param ButtonBg The button bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(dis->hDC, r, pressed ? theme::HeaderBg : theme::ButtonBg);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    drawRectFrame(dis->hDC, r, focus ? theme::Accent : theme::Border);

    char text[256] = {};
    /**
     * @brief Returns the current window text a.
     * @return The get window text a value.
     */
    GetWindowTextA(dis->hwndItem, text, sizeof(text));
    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(dis->hDC, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param Text The text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(dis->hDC, disabled ? RGB(96, 101, 110) : theme::Text);
    if (pressed) OffsetRect(&r, 1, 1);
    /**
     * @brief Draws text a using the supplied position and size.
     * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(dis->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

/**
 * @brief Handles enable process dark mode for this part of the project.
 */
static void enableProcessDarkMode()
{
    // Windows only exposes process-wide dark-menu/common-control opt-in through
    // newer uxtheme exports. Load them dynamically so the editor still runs on
    // older Windows versions.
    HMODULE uxtheme = LoadLibraryA("uxtheme.dll");
    if (!uxtheme) return;

    typedef int(WINAPI* SetPreferredAppModeFn)(int);
    typedef void(WINAPI* FlushMenuThemesFn)();

    SetPreferredAppModeFn setPreferredAppMode = reinterpret_cast<SetPreferredAppModeFn>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(135)));
    FlushMenuThemesFn flushMenuThemes = reinterpret_cast<FlushMenuThemesFn>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(136)));

    if (setPreferredAppMode)
        /**
         * @brief Handles set preferred app mode for this part of the project.
         * @return The set preferred app mode value.
         */
        setPreferredAppMode(1); // AllowDark.
    if (flushMenuThemes)
        /**
         * @brief Handles flush menu themes for this part of the project.
         * @return The flush menu themes value.
         */
        flushMenuThemes();

    /**
     * @brief Handles free library for this part of the project.
     * @param uxtheme The uxtheme value used by this operation.
     * @return The free library value.
     */
    FreeLibrary(uxtheme);
}

/**
 * @brief Handles enable dark title bar for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void enableDarkTitleBar(HWND hwnd)
{
    if (!hwnd) return;

    // Let Explorer-themed child controls and menus know this HWND prefers dark
    // mode when the OS supports it.
    HMODULE uxtheme = LoadLibraryA("uxtheme.dll");
    if (uxtheme)
    {
        typedef BOOL(WINAPI* AllowDarkModeForWindowFn)(HWND, BOOL);
        AllowDarkModeForWindowFn allowDarkModeForWindow = reinterpret_cast<AllowDarkModeForWindowFn>(GetProcAddress(uxtheme, MAKEINTRESOURCEA(133)));
        if (allowDarkModeForWindow)
            /**
             * @brief Handles allow dark mode for window for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param TRUE The true value used by this operation.
             * @return The allow dark mode for window value.
             */
            allowDarkModeForWindow(hwnd, TRUE);
        /**
         * @brief Handles free library for this part of the project.
         * @param uxtheme The uxtheme value used by this operation.
         * @return The free library value.
         */
        FreeLibrary(uxtheme);
    }

    HMODULE dwm = LoadLibraryA("dwmapi.dll");
    if (!dwm) return;

    typedef HRESULT(WINAPI* DwmSetWindowAttributeFn)(HWND, DWORD, LPCVOID, DWORD);
    DwmSetWindowAttributeFn setAttribute = reinterpret_cast<DwmSetWindowAttributeFn>(GetProcAddress(dwm, "DwmSetWindowAttribute"));
    if (setAttribute)
    {
        BOOL enabled = TRUE;
        /**
         * @brief Handles set attribute for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param enabled The enabled value used by this operation.
         * @return The set attribute value.
         */
        setAttribute(hwnd, 20, &enabled, sizeof(enabled)); // DWMWA_USE_IMMERSIVE_DARK_MODE on modern Windows 10/11.
        /**
         * @brief Handles set attribute for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param enabled The enabled value used by this operation.
         * @return The set attribute value.
         */
        setAttribute(hwnd, 19, &enabled, sizeof(enabled)); // Older Windows 10 builds used 19.

        // Windows 11+ honors these explicit non-client colors. Older versions
        // safely ignore the attributes, and the manual border repaint below is
        // used as a fallback for the visible frame line.
        COLORREF captionColor = theme::WindowBg; // DWMWA_CAPTION_COLOR = 35.
        COLORREF borderColor = theme::Border;    // DWMWA_BORDER_COLOR = 34.
        COLORREF textColor = theme::Text;        // DWMWA_TEXT_COLOR = 36.
        /**
         * @brief Handles set attribute for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param borderColor The border color value used by this operation.
         * @return The set attribute value.
         */
        setAttribute(hwnd, 34, &borderColor, sizeof(borderColor));
        /**
         * @brief Handles set attribute for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param captionColor The caption color value used by this operation.
         * @return The set attribute value.
         */
        setAttribute(hwnd, 35, &captionColor, sizeof(captionColor));
        /**
         * @brief Handles set attribute for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param textColor The text color value used by this operation.
         * @return The set attribute value.
         */
        setAttribute(hwnd, 36, &textColor, sizeof(textColor));
    }

    /**
     * @brief Handles free library for this part of the project.
     * @param dwm The dwm value used by this operation.
     * @return The free library value.
     */
    FreeLibrary(dwm);

    /**
     * @brief Sets the window pos to the value supplied by the caller.
     * @param hwnd The hwnd value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param SWP_FRAMECHANGED The swp_framechanged value used by this operation.
     * @return The set window pos value.
     */
    SetWindowPos(hwnd, nullptr, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
}

/**
 * @brief Handles paint dark window border for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void paintDarkWindowBorder(HWND hwnd)
{
    if (!hwnd || IsIconic(hwnd)) return;

    HDC hdc = GetWindowDC(hwnd);
    if (!hdc) return;

    RECT wr{};
    /**
     * @brief Returns the current window rect.
     * @param hwnd The hwnd value used by this operation.
     * @param wr The wr value used by this operation.
     * @return The get window rect value.
     */
    GetWindowRect(hwnd, &wr);
    /**
     * @brief Handles max for this part of the project.
     * @param left The left value used by this operation.
     * @return The max value.
     */
    RECT r{ 0, 0, max(1, wr.right - wr.left), max(1, wr.bottom - wr.top) };

    // This paints the visible frame line even on systems that do not support
    // DWMWA_BORDER_COLOR. DWM will still own the caption buttons/title text.
    HBRUSH borderBrush = CreateSolidBrush(theme::Border);
    HBRUSH darkBrush = CreateSolidBrush(theme::WindowBg);
    /**
     * @brief Handles frame rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param r The r value used by this operation.
     * @param borderBrush The border brush value used by this operation.
     * @return The frame rect value.
     */
    FrameRect(hdc, &r, borderBrush);
    /**
     * @brief Handles inflate rect for this part of the project.
     * @param r The r value used by this operation.
     * @return The inflate rect value.
     */
    InflateRect(&r, -1, -1);
    /**
     * @brief Handles frame rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param r The r value used by this operation.
     * @param darkBrush The dark brush value used by this operation.
     * @return The frame rect value.
     */
    FrameRect(hdc, &r, darkBrush);
    /**
     * @brief Handles delete object for this part of the project.
     * @param darkBrush The dark brush value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(darkBrush);
    /**
     * @brief Handles delete object for this part of the project.
     * @param borderBrush The border brush value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(borderBrush);

    /**
     * @brief Handles release dc for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param hdc The hdc value used by this operation.
     * @return The release dc value.
     */
    ReleaseDC(hwnd, hdc);
}

/**
 * @brief Stores or manages the menu draw data data used by this part of the project.
 */
struct MenuDrawData
{
    std::string text;
    bool topLevel = false;
    bool separator = false;
};

static std::vector<MenuDrawData*> gDarkMenuData;

/**
 * @brief Handles make menu draw data for this part of the project.
 * @param text The text value used by this operation.
 * @param topLevel The top level value used by this operation.
 * @param separator The separator value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static MenuDrawData* makeMenuDrawData(const char* text, bool topLevel, bool separator = false)
{
    MenuDrawData* data = new MenuDrawData();
    data->text = text ? text : "";
    data->topLevel = topLevel;
    data->separator = separator;
    /**
     * @brief Handles push_back for this part of the project.
     * @param data Game data used by this operation.
     * @return The push_back value.
     */
    gDarkMenuData.push_back(data);
    return data;
}

/**
 * @brief Handles release dark menu data for this part of the project.
 */
static void releaseDarkMenuData()
{
    for (size_t i = 0; i < gDarkMenuData.size(); ++i)
        delete gDarkMenuData[i];
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    gDarkMenuData.clear();
}

/**
 * @brief Handles menu text without ampersands for this part of the project.
 * @param in The in value used by this operation.
 * @return The menu text without ampersands value.
 */
static std::string menuTextWithoutAmpersands(const std::string& in)
{
    std::string out;
    /**
     * @brief Handles reserve for this part of the project.
     * @return The reserve value.
     */
    out.reserve(in.size());
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (in[i] == '&')
        {
            if (i + 1 < in.size() && in[i + 1] == '&')
            {
                /**
                 * @brief Handles push_back for this part of the project.
                 * @return The push_back value.
                 */
                out.push_back('&');
                ++i;
            }
            continue;
        }
        /**
         * @brief Handles push_back for this part of the project.
         * @param in The in value used by this operation.
         * @return The push_back value.
         */
        out.push_back(in[i]);
    }
    return out;
}

/**
 * @brief Handles split menu text for this part of the project.
 * @param raw The raw value used by this operation.
 * @param left The left value used by this operation.
 * @param right The right value used by this operation.
 */
static void splitMenuText(const std::string& raw, std::string& left, std::string& right)
{
    const std::string clean = menuTextWithoutAmpersands(raw);
    const size_t tab = clean.find('\t');
    if (tab == std::string::npos)
    {
        left = clean;
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        right.clear();
    }
    else
    {
        left = clean.substr(0, tab);
        right = clean.substr(tab + 1);
    }
}

/**
 * @brief Handles apply dark menu info for this part of the project.
 * @param menu The menu value used by this operation.
 * @param topLevel The top level value used by this operation.
 */
static void applyDarkMenuInfo(HMENU menu, bool topLevel)
{
    if (!menu) return;
    MENUINFO mi{};
    mi.cbSize = sizeof(mi);
    mi.fMask = MIM_BACKGROUND | MIM_STYLE;
    mi.hbrBack = topLevel ? themeWindowBrush() : themePanelBrush();
    mi.dwStyle = MNS_CHECKORBMP;
    /**
     * @brief Sets the menu info to the value supplied by the caller.
     * @param menu The menu value used by this operation.
     * @param mi The mi value used by this operation.
     * @return The set menu info value.
     */
    SetMenuInfo(menu, &mi);
}

/**
 * @brief Handles append dark menu item for this part of the project.
 * @param menu The menu value used by this operation.
 * @param id The id value used by this operation.
 * @param text The text value used by this operation.
 */
static void appendDarkMenuItem(HMENU menu, UINT_PTR id, const char* text)
{
    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_OWNERDRAW The mf_ownerdraw value used by this operation.
     * @param id The id value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_OWNERDRAW, id, reinterpret_cast<LPCSTR>(makeMenuDrawData(text, false)));
}

/**
 * @brief Handles append dark popup menu for this part of the project.
 * @param menu The menu value used by this operation.
 * @param popup The popup value used by this operation.
 * @param text The text value used by this operation.
 */
static void appendDarkPopupMenu(HMENU menu, HMENU popup, const char* text)
{
    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_OWNERDRAW The mf_ownerdraw value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_POPUP | MF_OWNERDRAW, reinterpret_cast<UINT_PTR>(popup), reinterpret_cast<LPCSTR>(makeMenuDrawData(text, true)));
}

/**
 * @brief Handles append dark separator for this part of the project.
 * @param menu The menu value used by this operation.
 */
static void appendDarkSeparator(HMENU menu)
{
    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_GRAYED The mf_grayed value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_OWNERDRAW | MF_GRAYED, 0, reinterpret_cast<LPCSTR>(makeMenuDrawData("", false, true)));
}

/**
 * @brief Handles menu text extent for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param text The text value used by this operation.
 * @return The menu text extent value.
 */
static SIZE menuTextExtent(HDC hdc, const std::string& text)
{
    SIZE size{ 0, 0 };
    if (!text.empty())
        /**
         * @brief Returns the current text extent point32 a.
         * @param hdc The hdc value used by this operation.
         * @param size The size value used by this operation.
         * @return The get text extent point32 a value.
         */
        GetTextExtentPoint32A(hdc, text.c_str(), static_cast<int>(text.size()), &size);
    return size;
}

/**
 * @brief Handles measure dark menu item for this part of the project.
 * @param mis The mis value used by this operation.
 */
static void measureDarkMenuItem(MEASUREITEMSTRUCT* mis)
{
    if (!mis || mis->CtlType != ODT_MENU) return;
    MenuDrawData* data = reinterpret_cast<MenuDrawData*>(mis->itemData);
    if (!data)
    {
        mis->itemWidth = 80;
        mis->itemHeight = 24;
        return;
    }
    if (data->separator)
    {
        mis->itemWidth = 220;
        mis->itemHeight = 9;
        return;
    }

    HDC hdc = GetDC(g.main ? g.main : nullptr);
    HFONT oldFont = hdc ? reinterpret_cast<HFONT>(SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT))) : nullptr;
    std::string left, right;
    /**
     * @brief Handles split menu text for this part of the project.
     * @param right The right value used by this operation.
     * @return The split menu text value.
     */
    splitMenuText(data->text, left, right);
    SIZE leftSize = hdc ? menuTextExtent(hdc, left) : SIZE{ static_cast<LONG>(left.size() * 7), 16 };
    SIZE rightSize = hdc ? menuTextExtent(hdc, right) : SIZE{ static_cast<LONG>(right.size() * 7), 16 };
    if (hdc && oldFont) SelectObject(hdc, oldFont);
    if (hdc) ReleaseDC(g.main ? g.main : nullptr, hdc);

    if (data->topLevel)
    {
        mis->itemWidth = static_cast<UINT>(max(42L, leftSize.cx + 22L));
        mis->itemHeight = static_cast<UINT>(max(24L, leftSize.cy + 10L));
    }
    else
    {
        const LONG accelSpace = right.empty() ? 0 : (rightSize.cx + 30L);
        mis->itemWidth = static_cast<UINT>(max(190L, leftSize.cx + accelSpace + 52L));
        mis->itemHeight = static_cast<UINT>(max(24L, leftSize.cy + 10L));
    }
}

/**
 * @brief Handles draw menu checkmark for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param r The r value used by this operation.
 * @param color The color value used by this operation.
 */
static void drawMenuCheckmark(HDC hdc, const RECT& r, COLORREF color)
{
    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HPEN oldPen = reinterpret_cast<HPEN>(SelectObject(hdc, pen));
    const int cx = r.left + 13;
    const int cy = r.top + ((r.bottom - r.top) / 2);
    /**
     * @brief Handles move to ex for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param cy The cy value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @return The move to ex value.
     */
    MoveToEx(hdc, cx - 4, cy, nullptr);
    /**
     * @brief Handles line to for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @return The line to value.
     */
    LineTo(hdc, cx - 1, cy + 4);
    /**
     * @brief Handles line to for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @return The line to value.
     */
    LineTo(hdc, cx + 7, cy - 5);
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldPen The old pen value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldPen);
    /**
     * @brief Handles delete object for this part of the project.
     * @param pen The pen value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(pen);
}

/**
 * @brief Handles draw dark menu item for this part of the project.
 * @param dis The dis value used by this operation.
 */
static void drawDarkMenuItem(const DRAWITEMSTRUCT* dis)
{
    if (!dis || dis->CtlType != ODT_MENU) return;
    MenuDrawData* data = reinterpret_cast<MenuDrawData*>(dis->itemData);
    if (!data) return;

    RECT r = dis->rcItem;
    const bool selected = (dis->itemState & ODS_SELECTED) != 0;
    const bool disabled = (dis->itemState & (ODS_DISABLED | ODS_GRAYED)) != 0;
    const bool checked = (dis->itemState & ODS_CHECKED) != 0;
    const COLORREF bg = selected ? theme::HeaderBg : (data->topLevel ? theme::WindowBg : theme::PanelBg);
    const COLORREF text = disabled ? RGB(94, 98, 108) : (selected ? RGB(255, 255, 255) : theme::Text);

    /**
     * @brief Handles fill rect color for this part of the project.
     * @param bg The bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(dis->hDC, r, bg);

    if (data->separator)
    {
        RECT line = r;
        line.left += 12;
        line.right -= 12;
        line.top += ((line.bottom - line.top) / 2);
        line.bottom = line.top + 1;
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param Border The border value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(dis->hDC, line, theme::Border);
        return;
    }

    if (selected)
    {
        RECT hi = r;
        /**
         * @brief Handles inflate rect for this part of the project.
         * @param hi The hi value used by this operation.
         * @return The inflate rect value.
         */
        InflateRect(&hi, -2, -2);
        /**
         * @brief Handles draw rect frame for this part of the project.
         * @param Border The border value used by this operation.
         * @return The draw rect frame value.
         */
        drawRectFrame(dis->hDC, hi, theme::Border);
    }

    std::string left, right;
    /**
     * @brief Handles split menu text for this part of the project.
     * @param right The right value used by this operation.
     * @return The split menu text value.
     */
    splitMenuText(data->text, left, right);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(dis->hDC, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param text The text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(dis->hDC, text);
    HFONT oldFont = reinterpret_cast<HFONT>(SelectObject(dis->hDC, GetStockObject(DEFAULT_GUI_FONT)));

    if (data->topLevel)
    {
        RECT textRc = r;
        /**
         * @brief Handles inflate rect for this part of the project.
         * @param textRc The text rc value used by this operation.
         * @return The inflate rect value.
         */
        InflateRect(&textRc, -10, 0);
        /**
         * @brief Draws text a using the supplied position and size.
         * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
         * @return The draw text a value.
         */
        DrawTextA(dis->hDC, left.c_str(), -1, &textRc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
    }
    else
    {
        RECT checkRc = r;
        checkRc.right = checkRc.left + 28;
        if (checked) drawMenuCheckmark(dis->hDC, checkRc, disabled ? RGB(94, 98, 108) : theme::Accent);

        RECT leftRc = r;
        leftRc.left += 30;
        leftRc.right -= right.empty() ? 12 : 96;
        /**
         * @brief Draws text a using the supplied position and size.
         * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
         * @return The draw text a value.
         */
        DrawTextA(dis->hDC, left.c_str(), -1, &leftRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);

        if (!right.empty())
        {
            RECT rightRc = r;
            rightRc.left = max(rightRc.left + 90, rightRc.right - 92);
            rightRc.right -= 14;
            /**
             * @brief Sets the text color to the value supplied by the caller.
             * @param MutedText The muted text value used by this operation.
             * @return The set text color value.
             */
            SetTextColor(dis->hDC, disabled ? RGB(94, 98, 108) : theme::MutedText);
            /**
             * @brief Draws text a using the supplied position and size.
             * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
             * @return The draw text a value.
             */
            DrawTextA(dis->hDC, right.c_str(), -1, &rightRc, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
        }
    }

    /**
     * @brief Selects the requested object.
     * @param oldFont The old font value used by this operation.
     * @return The select object value.
     */
    SelectObject(dis->hDC, oldFont);
}

// -----------------------------------------------------------------------------
// Small math helpers.
// -----------------------------------------------------------------------------
/**
 * @brief Handles i64mulscale for this part of the project.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param shift The shift value used by this operation.
 * @return The i64mulscale value.
 */
static long i64mulscale(long a, long b, int shift)
{
    return static_cast<long>((static_cast<std::int64_t>(a) * static_cast<std::int64_t>(b)) >> shift);
}

/**
 * @brief Handles mulscale14_local for this part of the project.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The mulscale14_local value.
 */
static long mulscale14_local(long a, long b) { return i64mulscale(a, b, 14); }

/**
 * @brief Handles divscale14_local for this part of the project.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @return The divscale14_local value.
 */
static long divscale14_local(long a, long b)
{
    if (b == 0) return 0;
    return static_cast<long>((static_cast<std::int64_t>(a) << 14) / b);
}

/**
 * @brief Handles scale_local for this part of the project.
 * @param a The a value used by this operation.
 * @param b The b value used by this operation.
 * @param c The c value used by this operation.
 * @return The scale_local value.
 */
static long scale_local(long a, long b, long c)
{
    if (c == 0) return 0;
    return static_cast<long>((static_cast<std::int64_t>(a) * static_cast<std::int64_t>(b)) / c);
}

/**
 * @brief Handles clamp_long for this part of the project.
 * @param v The v value used by this operation.
 * @param lo The lo value used by this operation.
 * @param hi The hi value used by this operation.
 * @return The clamp_long value.
 */
static long clamp_long(long v, long lo, long hi)
{
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

/**
 * @brief Handles clamp_int for this part of the project.
 * @param v The v value used by this operation.
 * @param lo The lo value used by this operation.
 * @param hi The hi value used by this operation.
 * @return The clamp_int value.
 */
static int clamp_int(int v, int lo, int hi)
{
    return (v < lo) ? lo : (v > hi) ? hi : v;
}

/**
 * @brief Handles dist2 for this part of the project.
 * @param ax The ax value used by this operation.
 * @param ay The ay value used by this operation.
 * @param bx The bx value used by this operation.
 * @param by The by value used by this operation.
 * @return The dist2 value.
 */
static double dist2(double ax, double ay, double bx, double by)
{
    const double dx = ax - bx, dy = ay - by;
    return dx * dx + dy * dy;
}

/**
 * @brief Handles point segment distance2 for this part of the project.
 * @param px The px value used by this operation.
 * @param py The py value used by this operation.
 * @param ax The ax value used by this operation.
 * @param ay The ay value used by this operation.
 * @param bx The bx value used by this operation.
 * @param by The by value used by this operation.
 * @param outT The out t value used by this operation.
 * @return The point segment distance2 value.
 */
static double pointSegmentDistance2(double px, double py, double ax, double ay, double bx, double by, double* outT = nullptr)
{
    const double vx = bx - ax;
    const double vy = by - ay;
    const double wx = px - ax;
    const double wy = py - ay;
    const double len2 = vx * vx + vy * vy;
    double t = 0.0;
    if (len2 > 0.0) t = (wx * vx + wy * vy) / len2;
    t = max(0.0, min(1.0, t));
    if (outT) *outT = t;
    const double cx = ax + vx * t;
    const double cy = ay + vy * t;
    return dist2(px, py, cx, cy);
}

/**
 * @brief Handles grid size for this part of the project.
 * @return The grid size value.
 */
static int gridSize()
{
    if (g.grid <= 0) return 1;
    const int shift = max(1, 11 - g.grid);
    return 1 << shift;
}

/**
 * @brief Handles snap point for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 */
static void snapPoint(long& x, long& y)
{
    if (!g.gridLock || g.grid <= 0) return;
    const int gs = gridSize();
    x = ((x + (gs >> 1)) / gs) * gs;
    y = ((y + (gs >> 1)) / gs) * gs;
}

/**
 * @brief Handles map to screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param mx The mx value used by this operation.
 * @param my The my value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 */
static void mapToScreen(HWND hwnd, long mx, long my, int& sx, int& sy)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const double z = static_cast<double>(g.zoom) / 16384.0;
    sx = static_cast<int>((rc.right - rc.left) * 0.5 + (static_cast<double>(mx - g.viewX) * z));
    sy = static_cast<int>((rc.bottom - rc.top) * 0.5 + (static_cast<double>(my - g.viewY) * z));
}

/**
 * @brief Handles screen to map for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @param snap The snap value used by this operation.
 * @return The screen to map value.
 */
static POINT screenToMap(HWND hwnd, int sx, int sy, bool snap)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const double z = static_cast<double>(g.zoom) / 16384.0;
    POINT p{};
    if (z <= 0.00001)
    {
        p.x = static_cast<LONG>(g.viewX);
        p.y = static_cast<LONG>(g.viewY);
    }
    else
    {
        p.x = static_cast<LONG>(std::llround(g.viewX + (sx - (rc.right - rc.left) * 0.5) / z));
        p.y = static_cast<LONG>(std::llround(g.viewY + (sy - (rc.bottom - rc.top) * 0.5) / z));
    }
    if (snap)
    {
        long x = p.x, y = p.y;
        /**
         * @brief Handles snap point for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The snap point value.
         */
        snapPoint(x, y);
        p.x = x; p.y = y;
    }
    return p;
}

/**
 * @brief Handles screen pixels to map for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param pixels The pixels value used by this operation.
 * @return The screen pixels to map value.
 */
static long screenPixelsToMap(HWND hwnd, int pixels)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const double z = static_cast<double>(g.zoom) / 16384.0;
    if (z <= 0.00001) return 1024;
    return static_cast<long>(std::ceil(static_cast<double>(pixels) / z));
}

// -----------------------------------------------------------------------------
// Forward declarations.
// -----------------------------------------------------------------------------
/**
 * @brief Handles update inspector for this part of the project.
 */
static void updateInspector();
/**
 * @brief Handles apply inspector edits for this part of the project.
 * @param useCurrentTile The use current tile value used by this operation.
 */
static void applyInspectorEdits(bool useCurrentTile);
/**
 * @brief Handles sync engine search globals for this part of the project.
 * @param s The s value used by this operation.
 */
static void syncEngineSearchGlobals(const Selection& s);
/**
 * @brief Handles update tile art panel for this part of the project.
 */
static void updateTileArtPanel();
/**
 * @brief Handles update grp edit panel for this part of the project.
 */
static void updateGrpEditPanel();
/**
 * @brief Handles run current map for this part of the project.
 */
static void runCurrentMap();
/**
 * @brief Handles import selected tile from png for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool importSelectedTileFromPng();
/**
 * @brief Handles export selected tile to png for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool exportSelectedTileToPng();
/**
 * @brief Handles save modified art files for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool saveModifiedArtFiles();
/**
 * @brief Handles module directory for this part of the project.
 * @return The module directory value.
 */
static std::string moduleDirectory();
/**
 * @brief Handles move ctl for this part of the project.
 * @param h The h value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param w The w value used by this operation.
 * @param ht The ht value used by this operation.
 */
static void moveCtl(HWND h, int x, int y, int w, int ht);

// -----------------------------------------------------------------------------
// UI utilities.
// -----------------------------------------------------------------------------
/**
 * @brief Handles set status for this part of the project.
 * @param fmt The fmt value used by this operation.
 */
static void setStatus(const char* fmt, ...)
{
    char buf[512];
    va_list va;
    /**
     * @brief Handles va_start for this part of the project.
     * @param va The va value used by this operation.
     * @param fmt The fmt value used by this operation.
     * @return The va_start value.
     */
    va_start(va, fmt);
    /**
     * @brief Handles _vsnprintf_s for this part of the project.
     * @param buf The buf value used by this operation.
     * @param _TRUNCATE The _truncate value used by this operation.
     * @param fmt The fmt value used by this operation.
     * @param va The va value used by this operation.
     * @return The _vsnprintf_s value.
     */
    _vsnprintf_s(buf, sizeof(buf), _TRUNCATE, fmt, va);
    /**
     * @brief Handles va_end for this part of the project.
     * @param va The va value used by this operation.
     * @return The va_end value.
     */
    va_end(va);
    g.status = buf;
    if (g.textureBar) InvalidateRect(g.textureBar, nullptr, FALSE);
    if (g.tileArt) updateTileArtPanel();
}

/**
 * @brief Handles update title for this part of the project.
 */
static void updateTitle()
{
    std::string title = "BuildX - ";
    title += g.boardPath.empty() ? "newboard.map" : g.boardPath;
    if (g.dirty || g.artDirty) title += " *";
    if (g.main) SetWindowTextA(g.main, title.c_str());
}

/**
 * @brief Handles set dirty for this part of the project.
 * @param dirty The dirty value used by this operation.
 */
static void setDirty(bool dirty = true)
{
    g.dirty = dirty;
    /**
     * @brief Handles update title for this part of the project.
     * @return The update title value.
     */
    updateTitle();
}

/**
 * @brief Handles set art dirty for this part of the project.
 * @param dirty The dirty value used by this operation.
 */
static void setArtDirty(bool dirty = true)
{
    g.artDirty = dirty;
    /**
     * @brief Handles update title for this part of the project.
     * @return The update title value.
     */
    updateTitle();
}

/**
 * @brief Handles mark dirty during drag for this part of the project.
 */
static void markDirtyDuringDrag()
{
    if (g.dragDirtySet) return;
    if (!g.dirty) setDirty(true);
    else g.dirty = true;
    g.dragDirtySet = true;
}

/**
 * @brief Handles request2 d refresh for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param immediate The immediate value used by this operation.
 */
static void request2DRefresh(HWND hwnd, bool immediate = false)
{
    if (!hwnd) return;

    const DWORD now = GetTickCount();
    const DWORD minMs = 15; // Cap high-frequency mouse redraws to about one screen refresh.
    const DWORD elapsed = now - g.last2DInvalidateTick;

    if (immediate || g.last2DInvalidateTick == 0 || elapsed >= minMs)
    {
        /**
         * @brief Handles kill timer for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param TIMER_2D_REFRESH The timer_2 d_refresh value used by this operation.
         * @return The kill timer value.
         */
        KillTimer(hwnd, ids::TIMER_2D_REFRESH);
        g.pending2DInvalidate = false;
        g.last2DInvalidateTick = now;
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param FALSE The false value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, FALSE);
        return;
    }

    if (!g.pending2DInvalidate)
    {
        g.pending2DInvalidate = true;
        const UINT delay = static_cast<UINT>(minMs - elapsed);
        /**
         * @brief Sets the timer to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @param TIMER_2D_REFRESH The timer_2 d_refresh value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The set timer value.
         */
        SetTimer(hwnd, ids::TIMER_2D_REFRESH, delay ? delay : 1, nullptr);
    }
}

/**
 * @brief Handles confirm discard changes for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool confirmDiscardChanges()
{
    if (!g.dirty && !g.artDirty) return true;

    const int r = MessageBoxA(g.main, "Save changes to the current map or tile art?", "Unsaved changes", MB_ICONQUESTION | MB_YESNOCANCEL);
    if (r == IDCANCEL) return false;
    if (r == IDNO) return true; // Discard changes and continue with New/Open.

    if (r == IDYES)
    {
        /**
         * @brief Handles send message for this part of the project.
         * @param main The main value used by this operation.
         * @param WM_COMMAND The wm_command value used by this operation.
         * @param M_FILE_SAVE The m_file_save value used by this operation.
         * @return The send message value.
         */
        SendMessage(g.main, WM_COMMAND, ids::M_FILE_SAVE, 0);
        return !g.dirty && !g.artDirty; // Save succeeded only if dirty flags were cleared.
    }

    return false;
}

/**
 * @brief Handles refresh all views for this part of the project.
 */
static void refreshAllViews()
{
    if (g.view2d) InvalidateRect(g.view2d, nullptr, FALSE);
    if (g.tileArt) InvalidateRect(g.tileArt, nullptr, FALSE);
    if (g.grpEdit) InvalidateRect(g.grpEdit, nullptr, FALSE);
    if (g.textureBar) InvalidateRect(g.textureBar, nullptr, FALSE);
    if (g.inspector) InvalidateRect(g.inspector, nullptr, FALSE);
}

/**
 * @brief Handles make main menu for this part of the project.
 * @return The make main menu value.
 */
static HMENU makeMainMenu()
{
    /**
     * @brief Handles release dark menu data for this part of the project.
     * @return The release dark menu data value.
     */
    releaseDarkMenuData();

    HMENU menu = CreateMenu();
    HMENU file = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_NEW The m_file_new value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_NEW, "&New\tCtrl+N");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_OPEN The m_file_open value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_OPEN, "&Open...\tCtrl+O");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_OPEN_GRP The m_file_open_grp value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_OPEN_GRP, "Open From &GRP...");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param file The file value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(file);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_SAVE The m_file_save value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_SAVE, "&Save\tCtrl+S");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_SAVE_AS The m_file_save_as value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_SAVE_AS, "Save &As...");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param file The file value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(file);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_RUN_MAP The m_file_run_map value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_RUN_MAP, "&Run Map\tF5");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param file The file value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(file);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param file The file value used by this operation.
     * @param M_FILE_EXIT The m_file_exit value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(file, ids::M_FILE_EXIT, "E&xit");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param file The file value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(file, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param file The file value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, file, "&File");

    HMENU run = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param run The run value used by this operation.
     * @param M_FILE_RUN_MAP The m_file_run_map value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(run, ids::M_FILE_RUN_MAP, "&Run Current Map\tF5");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param run The run value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(run, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param run The run value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, run, "&Run");

    HMENU view = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_2D The m_view_2 d value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_2D, "Show &2D Editor\tF2");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_3D The m_view_3 d value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_3D, "Show &3D Editor\tF3");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_TILE_ART The m_view_tile_art value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_TILE_ART, "Show &Tile Art\tF4");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_GRPEDIT The m_view_grpedit value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_GRPEDIT, "Show &GRP Edit\tF6");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param view The view value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(view);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_ZOOM_IN The m_view_zoom_in value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_ZOOM_IN, "Zoom &In");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_ZOOM_OUT The m_view_zoom_out value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_ZOOM_OUT, "Zoom &Out");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_GRID The m_view_grid value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_GRID, "Cycle &Grid\tG");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_GRID_LOCK The m_view_grid_lock value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_GRID_LOCK, "&Grid Lock\tL");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param view The view value used by this operation.
     * @param M_VIEW_SHOW_TAGS The m_view_show_tags value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(view, ids::M_VIEW_SHOW_TAGS, "Show &Tags\tCtrl+T");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param view The view value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(view, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param view The view value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, view, "&View");

    HMENU edit = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_BEGIN_DRAW The m_edit_begin_draw value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_BEGIN_DRAW, "Begin/Add Sector Point\tSpace");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_CLOSE_DRAW The m_edit_close_draw value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_CLOSE_DRAW, "Close Drawn Sector\tEnter");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_CANCEL_DRAW The m_edit_cancel_draw value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_CANCEL_DRAW, "Cancel Sector Drawing\tEsc");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param edit The edit value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(edit);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_INSERT_POINT The m_edit_insert_point value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_INSERT_POINT, "Insert Point\tIns");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_INSERT_SPRITE The m_edit_insert_sprite value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_INSERT_SPRITE, "Insert Sprite\tS");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_DELETE The m_edit_delete value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_DELETE, "Delete Selection\tDel");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param edit The edit value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(edit);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_COPY_PROPS The m_edit_copy_props value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_COPY_PROPS, "Copy Properties\tTab");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_PASTE_PROPS The m_edit_paste_props value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_PASTE_PROPS, "Paste Properties\tEnter");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_APPLY_TEXTURE The m_edit_apply_texture value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_APPLY_TEXTURE, "Apply Selected Texture\tV");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param edit The edit value used by this operation.
     * @param M_EDIT_PROPERTIES The m_edit_properties value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(edit, ids::M_EDIT_PROPERTIES, "Properties...\tAlt+Enter");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param edit The edit value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(edit, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param edit The edit value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, edit, "&Edit");

    HMENU tools = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_RELINK The m_tools_relink value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_RELINK, "Repair Red-Wall Links");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_SET_START The m_tools_set_start value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_SET_START, "Set Player Start Here\tScroll Lock");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param tools The tools value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(tools);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_TOGGLE_BLOCKING The m_tools_toggle_blocking value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_TOGGLE_BLOCKING, "Toggle Blocking\tB");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_TOGGLE_ONEWAY The m_tools_toggle_oneway value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_TOGGLE_ONEWAY, "Toggle One-Way\t1");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_TOGGLE_MASKED The m_tools_toggle_masked value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_TOGGLE_MASKED, "Toggle Masked Wall\tM");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_TOGGLE_TRANSLUCENT The m_tools_toggle_translucent value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_TOGGLE_TRANSLUCENT, "Toggle Translucency\tT");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_TOGGLE_PARALLAX The m_tools_toggle_parallax value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_TOGGLE_PARALLAX, "Toggle Parallax\tP");
    /**
     * @brief Handles append dark separator for this part of the project.
     * @param tools The tools value used by this operation.
     * @return The append dark separator value.
     */
    appendDarkSeparator(tools);
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_SHADE_UP The m_tools_shade_up value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_SHADE_UP, "Shade Darker\t-");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_SHADE_DOWN The m_tools_shade_down value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_SHADE_DOWN, "Shade Brighter\t+");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_Z_UP The m_tools_z_up value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_Z_UP, "Raise Z\tPgUp");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param tools The tools value used by this operation.
     * @param M_TOOLS_Z_DOWN The m_tools_z_down value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(tools, ids::M_TOOLS_Z_DOWN, "Lower Z\tPgDn");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param tools The tools value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(tools, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param tools The tools value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, tools, "&Tools");

    HMENU texture = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param texture The texture value used by this operation.
     * @param M_TEXTURE_GOTO The m_texture_goto value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(texture, ids::M_TEXTURE_GOTO, "Goto Tile...");
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param texture The texture value used by this operation.
     * @param M_TEXTURE_TOGGLE_SIZE The m_texture_toggle_size value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(texture, ids::M_TEXTURE_TOGGLE_SIZE, "Expand/Collapse Texture Browser");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param texture The texture value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(texture, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param texture The texture value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, texture, "&Texture");

    HMENU help = CreatePopupMenu();
    /**
     * @brief Handles append dark menu item for this part of the project.
     * @param help The help value used by this operation.
     * @param M_HELP_KEYS The m_help_keys value used by this operation.
     * @return The append dark menu item value.
     */
    appendDarkMenuItem(help, ids::M_HELP_KEYS, "Keyboard Help");
    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param help The help value used by this operation.
     * @param false The false value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(help, false);
    /**
     * @brief Handles append dark popup menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @param help The help value used by this operation.
     * @return The append dark popup menu value.
     */
    appendDarkPopupMenu(menu, help, "&Help");

    /**
     * @brief Handles apply dark menu info for this part of the project.
     * @param menu The menu value used by this operation.
     * @param true The true value used by this operation.
     * @return The apply dark menu info value.
     */
    applyDarkMenuInfo(menu, true);
    return menu;
}

// -----------------------------------------------------------------------------
// Tiny modal input box, no resource file required.
// -----------------------------------------------------------------------------
/**
 * @brief Stores or manages the input box state data used by this part of the project.
 */
struct InputBoxState
{
    std::string title;
    std::string label;
    std::string value;
    bool done = false;
    bool ok = false;
    HWND edit = nullptr;
};

/**
 * @brief Handles input box proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The input box proc value.
 */
static LRESULT CALLBACK InputBoxProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    InputBoxState* st = reinterpret_cast<InputBoxState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    switch (msg)
    {
    case WM_CREATE:
    {
        st = reinterpret_cast<InputBoxState*>(reinterpret_cast<CREATESTRUCTA*>(lp)->lpCreateParams);
        /**
         * @brief Sets the window long ptr a to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @param GWLP_USERDATA The gwlp_userdata value used by this operation.
         * @return The set window long ptr a value.
         */
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        /**
         * @brief Handles enable dark title bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The enable dark title bar value.
         */
        enableDarkTitleBar(hwnd);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("STATIC", st->label.c_str(), WS_CHILD | WS_VISIBLE, 12, 12, 340, 18, hwnd, nullptr, g.inst, nullptr);
        st->edit = CreateWindowExA(WS_EX_CLIENTEDGE, "EDIT", st->value.c_str(), WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
            12, 38, 340, 24, hwnd, reinterpret_cast<HMENU>(1), g.inst, nullptr);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param BS_OWNERDRAW The bs_ownerdraw value used by this operation.
         * @param hwnd The hwnd value used by this operation.
         * @param inst The inst value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | BS_OWNERDRAW, 196, 74, 72, 26, hwnd, reinterpret_cast<HMENU>(IDOK), g.inst, nullptr);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param BS_OWNERDRAW The bs_ownerdraw value used by this operation.
         * @param hwnd The hwnd value used by this operation.
         * @param inst The inst value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 280, 74, 72, 26, hwnd, reinterpret_cast<HMENU>(IDCANCEL), g.inst, nullptr);
        /**
         * @brief Handles send message a for this part of the project.
         * @return The send message a value.
         */
        SendMessageA(st->edit, EM_SETSEL, 0, -1);
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param edit The edit value used by this operation.
         * @return The set focus value.
         */
        SetFocus(st->edit);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_ERASEBKGND:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        RECT rc{};
        /**
         * @brief Returns the current client rect.
         * @param hwnd The hwnd value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        GetClientRect(hwnd, &rc);
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param rc The rc value used by this operation.
         * @param PanelBg The panel bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, rc, theme::PanelBg);
        return 1;
    }
    case WM_DRAWITEM:
        /**
         * @brief Handles draw dark button for this part of the project.
         * @return The draw dark button value.
         */
        drawDarkButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK)
        {
            char buf[512] = {};
            /**
             * @brief Returns the current window text a.
             * @return The get window text a value.
             */
            GetWindowTextA(st->edit, buf, sizeof(buf));
            st->value = buf;
            st->ok = true;
            st->done = true;
            /**
             * @brief Handles destroy window for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @return The destroy window value.
             */
            DestroyWindow(hwnd);
            return 0;
        }
        if (LOWORD(wp) == IDCANCEL)
        {
            st->ok = false;
            st->done = true;
            /**
             * @brief Handles destroy window for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @return The destroy window value.
             */
            DestroyWindow(hwnd);
            return 0;
        }
        break;
    case WM_CLOSE:
        if (st) { st->ok = false; st->done = true; }
        /**
         * @brief Handles destroy window for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The destroy window value.
         */
        DestroyWindow(hwnd);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles prompt string for this part of the project.
 * @param title The title value used by this operation.
 * @param label The label value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptString(const char* title, const char* label, std::string& value)
{
    static bool registered = false;
    if (!registered)
    {
        WNDCLASSA wc{};
        wc.lpfnWndProc = InputBoxProc;
        wc.hInstance = g.inst;
        wc.lpszClassName = "BuildEditorInputBox";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = themePanelBrush();
        /**
         * @brief Handles register class a for this part of the project.
         * @param wc The wc value used by this operation.
         * @return The register class a value.
         */
        RegisterClassA(&wc);
        registered = true;
    }

    InputBoxState st;
    st.title = title ? title : "Input";
    st.label = label ? label : "Value:";
    st.value = value;

    RECT pr{};
    /**
     * @brief Returns the current window rect.
     * @param main The main value used by this operation.
     * @param pr The pr value used by this operation.
     * @return The get window rect value.
     */
    GetWindowRect(g.main, &pr);
    const int w = 374, h = 138;
    const int x = pr.left + ((pr.right - pr.left) - w) / 2;
    const int y = pr.top + ((pr.bottom - pr.top) - h) / 2;
    HWND hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "BuildEditorInputBox", st.title.c_str(),
        WS_CAPTION | WS_SYSMENU | WS_POPUP, x, y, w, h, g.main, nullptr, g.inst, &st);
    if (!hwnd) return false;

    /**
     * @brief Handles enable window for this part of the project.
     * @param main The main value used by this operation.
     * @param FALSE The false value used by this operation.
     * @return The enable window value.
     */
    EnableWindow(g.main, FALSE);
    /**
     * @brief Handles show window for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param SW_SHOW The sw_show value used by this operation.
     * @return The show window value.
     */
    ShowWindow(hwnd, SW_SHOW);
    MSG msg{};
    while (!st.done && GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageA(hwnd, &msg))
        {
            /**
             * @brief Handles translate message for this part of the project.
             * @param msg The msg value used by this operation.
             * @return The translate message value.
             */
            TranslateMessage(&msg);
            /**
             * @brief Handles dispatch message a for this part of the project.
             * @param msg The msg value used by this operation.
             * @return The dispatch message a value.
             */
            DispatchMessageA(&msg);
        }
    }
    /**
     * @brief Handles enable window for this part of the project.
     * @param main The main value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The enable window value.
     */
    EnableWindow(g.main, TRUE);
    /**
     * @brief Sets the active window to the value supplied by the caller.
     * @param main The main value used by this operation.
     * @return The set active window value.
     */
    SetActiveWindow(g.main);

    if (st.ok) value = st.value;
    return st.ok;
}

/**
 * @brief Handles prompt long for this part of the project.
 * @param title The title value used by this operation.
 * @param label The label value used by this operation.
 * @param value Value to set or check.
 * @param minv The minv value used by this operation.
 * @param maxv The maxv value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptLong(const char* title, const char* label, long& value, long minv, long maxv)
{
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%ld", value);
    std::string s = buf;
    if (!promptString(title, label, s)) return false;
    char* end = nullptr;
    long v = std::strtol(s.c_str(), &end, 0);
    if (!end || *end != 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "That was not a valid number.", "Input", MB_ICONERROR);
        return false;
    }
    value = clamp_long(v, minv, maxv);
    return true;
}

/**
 * @brief Stores or manages the choice box state data used by this part of the project.
 */
struct ChoiceBoxState
{
    std::string title;
    std::string label;
    std::vector<std::string> items;
    int selected = 0;
    bool done = false;
    bool ok = false;
    HWND list = nullptr;
};

/**
 * @brief Handles finish choice box for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param st The st value used by this operation.
 * @param ok The ok value used by this operation.
 */
static void finishChoiceBox(HWND hwnd, ChoiceBoxState* st, bool ok)
{
    if (!st) return;
    st->ok = ok;
    if (ok && st->list)
    {
        const int sel = static_cast<int>(SendMessageA(st->list, LB_GETCURSEL, 0, 0));
        if (sel != LB_ERR) st->selected = sel;
    }
    st->done = true;
    /**
     * @brief Handles destroy window for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The destroy window value.
     */
    DestroyWindow(hwnd);
}

/**
 * @brief Handles choice box proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The choice box proc value.
 */
static LRESULT CALLBACK ChoiceBoxProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    ChoiceBoxState* st = reinterpret_cast<ChoiceBoxState*>(GetWindowLongPtrA(hwnd, GWLP_USERDATA));
    switch (msg)
    {
    case WM_CREATE:
    {
        st = reinterpret_cast<ChoiceBoxState*>(reinterpret_cast<CREATESTRUCTA*>(lp)->lpCreateParams);
        /**
         * @brief Sets the window long ptr a to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @param GWLP_USERDATA The gwlp_userdata value used by this operation.
         * @return The set window long ptr a value.
         */
        SetWindowLongPtrA(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(st));
        /**
         * @brief Handles enable dark title bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The enable dark title bar value.
         */
        enableDarkTitleBar(hwnd);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("STATIC", st->label.c_str(), WS_CHILD | WS_VISIBLE, 12, 12, 396, 18, hwnd, nullptr, g.inst, nullptr);
        st->list = CreateWindowExA(WS_EX_CLIENTEDGE, "LISTBOX", "",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
            12, 36, 396, 232, hwnd, reinterpret_cast<HMENU>(1001), g.inst, nullptr);
        for (const std::string& item : st->items)
            /**
             * @brief Handles send message a for this part of the project.
             * @return The send message a value.
             */
            SendMessageA(st->list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(item.c_str()));
        /**
         * @brief Handles send message a for this part of the project.
         * @return The send message a value.
         */
        SendMessageA(st->list, LB_SETCURSEL, clamp_int(st->selected, 0, static_cast<int>(st->items.size()) - 1), 0);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param BS_OWNERDRAW The bs_ownerdraw value used by this operation.
         * @param hwnd The hwnd value used by this operation.
         * @param inst The inst value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("BUTTON", "OK", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON | BS_OWNERDRAW, 252, 280, 72, 26, hwnd, reinterpret_cast<HMENU>(IDOK), g.inst, nullptr);
        /**
         * @brief Creates a new window a and returns it to the caller.
         * @param BS_OWNERDRAW The bs_ownerdraw value used by this operation.
         * @param hwnd The hwnd value used by this operation.
         * @param inst The inst value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The create window a value.
         */
        CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_OWNERDRAW, 336, 280, 72, 26, hwnd, reinterpret_cast<HMENU>(IDCANCEL), g.inst, nullptr);
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param list The list value used by this operation.
         * @return The set focus value.
         */
        SetFocus(st->list);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_ERASEBKGND:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        RECT rc{};
        /**
         * @brief Returns the current client rect.
         * @param hwnd The hwnd value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        GetClientRect(hwnd, &rc);
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param rc The rc value used by this operation.
         * @param PanelBg The panel bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, rc, theme::PanelBg);
        return 1;
    }
    case WM_DRAWITEM:
        /**
         * @brief Handles draw dark button for this part of the project.
         * @return The draw dark button value.
         */
        drawDarkButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK || (LOWORD(wp) == 1001 && HIWORD(wp) == LBN_DBLCLK))
        {
            /**
             * @brief Handles finish choice box for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param st The st value used by this operation.
             * @param true The true value used by this operation.
             * @return The finish choice box value.
             */
            finishChoiceBox(hwnd, st, true);
            return 0;
        }
        if (LOWORD(wp) == IDCANCEL)
        {
            /**
             * @brief Handles finish choice box for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param st The st value used by this operation.
             * @param false The false value used by this operation.
             * @return The finish choice box value.
             */
            finishChoiceBox(hwnd, st, false);
            return 0;
        }
        break;
    case WM_CLOSE:
        /**
         * @brief Handles finish choice box for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param st The st value used by this operation.
         * @param false The false value used by this operation.
         * @return The finish choice box value.
         */
        finishChoiceBox(hwnd, st, false);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles choose string index for this part of the project.
 * @param title The title value used by this operation.
 * @param label The label value used by this operation.
 * @param items The items value used by this operation.
 * @param selected The selected value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool chooseStringIndex(const char* title, const char* label, const std::vector<std::string>& items, int& selected)
{
    if (items.empty()) return false;

    static bool registered = false;
    if (!registered)
    {
        WNDCLASSA wc{};
        wc.lpfnWndProc = ChoiceBoxProc;
        wc.hInstance = g.inst;
        wc.lpszClassName = "BuildEditorChoiceBox";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        wc.hbrBackground = themePanelBrush();
        /**
         * @brief Handles register class a for this part of the project.
         * @param wc The wc value used by this operation.
         * @return The register class a value.
         */
        RegisterClassA(&wc);
        registered = true;
    }

    ChoiceBoxState st;
    st.title = title ? title : "Choose";
    st.label = label ? label : "Choose an item:";
    st.items = items;
    st.selected = selected;

    RECT pr{};
    /**
     * @brief Returns the current window rect.
     * @param main The main value used by this operation.
     * @param pr The pr value used by this operation.
     * @return The get window rect value.
     */
    GetWindowRect(g.main, &pr);
    const int w = 432, h = 350;
    const int x = pr.left + ((pr.right - pr.left) - w) / 2;
    const int y = pr.top + ((pr.bottom - pr.top) - h) / 2;
    HWND hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "BuildEditorChoiceBox", st.title.c_str(),
        WS_CAPTION | WS_SYSMENU | WS_POPUP, x, y, w, h, g.main, nullptr, g.inst, &st);
    if (!hwnd) return false;

    /**
     * @brief Handles enable window for this part of the project.
     * @param main The main value used by this operation.
     * @param FALSE The false value used by this operation.
     * @return The enable window value.
     */
    EnableWindow(g.main, FALSE);
    /**
     * @brief Handles show window for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param SW_SHOW The sw_show value used by this operation.
     * @return The show window value.
     */
    ShowWindow(hwnd, SW_SHOW);
    MSG msg{};
    while (!st.done && GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        if (!IsDialogMessageA(hwnd, &msg))
        {
            /**
             * @brief Handles translate message for this part of the project.
             * @param msg The msg value used by this operation.
             * @return The translate message value.
             */
            TranslateMessage(&msg);
            /**
             * @brief Handles dispatch message a for this part of the project.
             * @param msg The msg value used by this operation.
             * @return The dispatch message a value.
             */
            DispatchMessageA(&msg);
        }
    }
    /**
     * @brief Handles enable window for this part of the project.
     * @param main The main value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The enable window value.
     */
    EnableWindow(g.main, TRUE);
    /**
     * @brief Sets the active window to the value supplied by the caller.
     * @param main The main value used by this operation.
     * @return The set active window value.
     */
    SetActiveWindow(g.main);

    if (st.ok) selected = st.selected;
    return st.ok;
}

// -----------------------------------------------------------------------------
// BUILD map editing helpers.
// -----------------------------------------------------------------------------
/**
 * @brief Handles owner sector of wall for this part of the project.
 * @param wallnum The wallnum value used by this operation.
 * @return The owner sector of wall value.
 */
static short ownerSectorOfWall(short wallnum)
{
    if (wallnum < 0 || wallnum >= numwalls) return -1;
    for (short s = 0; s < numsectors; ++s)
    {
        const int start = sector[s].wallptr;
        const int end = start + sector[s].wallnum;
        if (wallnum >= start && wallnum < end) return s;
    }
    return -1;
}

/**
 * @brief Handles wall length for this part of the project.
 * @param wi The wi value used by this operation.
 * @return The wall length value.
 */
static long wallLength(short wi)
{
    if (wi < 0 || wi >= numwalls) return 0;
    const walltype& w = wall[wi];
    if (w.point2 < 0 || w.point2 >= numwalls) return 0;
    const long dx = wall[w.point2].x - w.x;
    const long dy = wall[w.point2].y - w.y;
    return ksqrt(dx * dx + dy * dy);
}

/**
 * @brief Handles fix wall repeat for this part of the project.
 * @param wi The wi value used by this operation.
 */
static void fixWallRepeat(short wi)
{
    if (wi < 0 || wi >= numwalls) return;
    long len = wallLength(wi);
    wall[wi].xrepeat = static_cast<char>(clamp_long((len + 4) >> 3, 1, 255));
    if (wall[wi].yrepeat == 0) wall[wi].yrepeat = 8;
}

/**
 * @brief Stores or manages the edge key data used by this part of the project.
 */
struct EdgeKey
{
    long x1, y1, x2, y2;

    EdgeKey() : x1(0), y1(0), x2(0), y2(0) {}
    EdgeKey(long ax, long ay, long bx, long by) : x1(ax), y1(ay), x2(bx), y2(by) {}

    bool operator==(const EdgeKey& other) const
    {
        return x1 == other.x1 && y1 == other.y1 && x2 == other.x2 && y2 == other.y2;
    }
};

/**
 * @brief Stores or manages the edge key hash data used by this part of the project.
 */
struct EdgeKeyHash
{
    std::size_t operator()(const EdgeKey& k) const
    {
        std::uint64_t h = 1469598103934665603ull;
        hashMix(h, k.x1);
        hashMix(h, k.y1);
        hashMix(h, k.x2);
        hashMix(h, k.y2);
        return static_cast<std::size_t>(h);
    }

    static void hashMix(std::uint64_t& h, long v)
    {
        const std::uint64_t x = static_cast<std::uint64_t>(static_cast<std::int64_t>(v));
        h ^= x + 0x9e3779b97f4a7c15ull + (h << 6) + (h >> 2);
        h *= 1099511628211ull;
    }
};

/**
 * @brief Handles build wall owner list for this part of the project.
 * @param owners The owners value used by this operation.
 */
static void buildWallOwnerList(std::vector<short>& owners)
{
    /**
     * @brief Handles assign for this part of the project.
     * @return The assign value.
     */
    owners.assign(numwalls > 0 ? numwalls : 0, static_cast<short>(-1));
    for (short s = 0; s < numsectors; ++s)
    {
        const int start = sector[s].wallptr;
        const int end = start + sector[s].wallnum;
        if (start < 0) continue;
        for (int i = start; i < end && i < numwalls; ++i)
        {
            if (i >= 0) owners[static_cast<size_t>(i)] = s;
        }
    }
}

/**
 * @brief Handles rebuild sector links for this part of the project.
 */
static void rebuildSectorLinks()
{
    for (short i = 0; i < numwalls; ++i)
    {
        wall[i].nextwall = -1;
        wall[i].nextsector = -1;
    }

    std::vector<short> owner;
    /**
     * @brief Handles build wall owner list for this part of the project.
     * @param owner The owner value used by this operation.
     * @return The build wall owner list value.
     */
    buildWallOwnerList(owner);

    std::unordered_multimap<EdgeKey, short, EdgeKeyHash> openEdges;
    /**
     * @brief Handles reserve for this part of the project.
     * @return The reserve value.
     */
    openEdges.reserve(static_cast<size_t>(max(1, numwalls * 2)));

    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].point2 < 0 || wall[i].point2 >= numwalls) continue;
        if (i >= static_cast<short>(owner.size()) || owner[i] < 0) continue;

        const walltype& a0 = wall[i];
        const walltype& a1 = wall[a0.point2];
        /**
         * @brief Handles key for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The key value.
         */
        const EdgeKey key(a0.x, a0.y, a1.x, a1.y);
        /**
         * @brief Handles reverse for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The reverse value.
         */
        const EdgeKey reverse(a1.x, a1.y, a0.x, a0.y);

        auto range = openEdges.equal_range(reverse);
        auto match = range.second;
        for (auto it = range.first; it != range.second; ++it)
        {
            const short j = it->second;
            if (j >= 0 && j < numwalls && j < static_cast<short>(owner.size()) && owner[j] >= 0 && owner[j] != owner[i])
            {
                match = it;
                break;
            }
        }

        if (match != range.second)
        {
            const short j = match->second;
            wall[i].nextwall = j;
            wall[i].nextsector = owner[j];
            wall[j].nextwall = i;
            wall[j].nextsector = owner[i];
            /**
             * @brief Handles erase for this part of the project.
             * @param match The match value used by this operation.
             * @return The erase value.
             */
            openEdges.erase(match);
        }
        else
        {
            /**
             * @brief Handles emplace for this part of the project.
             * @param key Input key used by this operation.
             * @param i The i value used by this operation.
             * @return The emplace value.
             */
            openEdges.emplace(key, i);
        }
    }
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Red-wall links rebuilt.");
}

/**
 * @brief Handles refresh tile list for this part of the project.
 */
static void refreshTileList()
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.tileList.clear();
    for (short i = 0; i < MAXTILES; ++i)
        if (tilesizx[i] > 0 && tilesizy[i] > 0)
            /**
             * @brief Handles push_back for this part of the project.
             * @param i The i value used by this operation.
             * @return The push_back value.
             */
            g.tileList.push_back(i);
    if (g.tileList.empty()) g.tileList.push_back(0);
    g.tileScroll = clamp_int(g.tileScroll, 0, max(0, static_cast<int>(g.tileList.size()) - 1));
}

/**
 * @brief Handles tile list index for this part of the project.
 * @param tile ART tile index to draw or inspect.
 * @return The tile list index value.
 */
static int tileListIndex(short tile)
{
    for (int i = 0; i < static_cast<int>(g.tileList.size()); ++i)
        if (g.tileList[i] == tile) return i;
    return 0;
}

/**
 * @brief Handles center texture bar on selected for this part of the project.
 */
static void centerTextureBarOnSelected()
{
    if (g.tileList.empty()) return;
    g.tileScroll = max(0, tileListIndex(g.selectedTile) - 2);
    if (g.textureBar) InvalidateRect(g.textureBar, nullptr, FALSE);
    if (g.tileArt) updateTileArtPanel();
}

/**
 * @brief Handles init new map for this part of the project.
 */
static void initNewMap()
{
    std::memset(sector, 0, sizeof(sector));
    std::memset(wall, 0, sizeof(wall));
    std::memset(sprite, 0, sizeof(sprite));
    /**
     * @brief Handles initspritelists for this part of the project.
     * @return The initspritelists value.
     */
    initspritelists();

    numsectors = 1;
    numwalls = 4;

    sectortype& s = sector[0];
    s.wallptr = 0;
    s.wallnum = 4;
    s.ceilingz = -32768;
    s.floorz = 32768;
    s.ceilingpicnum = 0;
    s.floorpicnum = 0;
    s.ceilingheinum = 0;
    s.floorheinum = 0;
    s.ceilingshade = 0;
    s.floorshade = 0;
    s.visibility = 0;
    s.extra = -1;

    const long x0 = 24576, y0 = 24576, x1 = 40960, y1 = 40960;
    const long xs[4] = { x0, x1, x1, x0 };
    const long ys[4] = { y0, y0, y1, y1 };
    for (int i = 0; i < 4; ++i)
    {
        wall[i].x = xs[i];
        wall[i].y = ys[i];
        wall[i].point2 = static_cast<short>((i + 1) & 3);
        wall[i].nextwall = -1;
        wall[i].nextsector = -1;
        wall[i].picnum = 0;
        wall[i].overpicnum = 0;
        wall[i].shade = 0;
        wall[i].pal = 0;
        wall[i].xrepeat = 8;
        wall[i].yrepeat = 8;
        wall[i].extra = -1;
        /**
         * @brief Handles fix wall repeat for this part of the project.
         * @return The fix wall repeat value.
         */
        fixWallRepeat(static_cast<short>(i));
    }

    g.cam.x = 32768;
    g.cam.y = 32768;
    g.cam.z = 0;
    g.cam.ang = 1536;
    g.cam.horiz = 100;
    g.cam.sect = 0;
    g.viewX = g.cam.x;
    g.viewY = g.cam.y;
    g.startx = g.cam.x;
    g.starty = g.cam.y;
    g.startz = g.cam.z;
    g.startang = g.cam.ang;
    g.startsect = g.cam.sect;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.sel.clear();
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    g.drawingSector = false;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.drawPts.clear();
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
}

/**
 * @brief Handles load map file for this part of the project.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool loadMapFile(const char* path)
{
    if (!path || !path[0]) return false;
    char filename[MAX_PATH];
    std::strncpy(filename, path, sizeof(filename) - 1);
    /**
     * @brief Handles sizeof for this part of the project.
     * @param filename Name of the file to load or save.
     * @return The sizeof value.
     */
    filename[sizeof(filename) - 1] = 0;

    long px = 32768, py = 32768, pz = 0;
    short a = 1536, s = -1;
    if (loadboard(filename, &px, &py, &pz, &a, &s) < 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONWARNING The mb_iconwarning value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not load that map. A new square map was created instead.", "Open map", MB_ICONWARNING);
        /**
         * @brief Handles init new map for this part of the project.
         * @return The init new map value.
         */
        initNewMap();
        return false;
    }

    g.boardPath = path;
    g.boardFromGrp = false;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.boardGrpPath.clear();
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.boardGrpEntry.clear();
    g.cam.x = px; g.cam.y = py; g.cam.z = pz; g.cam.ang = a; g.cam.sect = s; g.cam.horiz = 100;
    /**
     * @brief Handles updatesector for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param sect The sect value used by this operation.
     * @return The updatesector value.
     */
    updatesector(g.cam.x, g.cam.y, &g.cam.sect);
    g.viewX = g.cam.x;
    g.viewY = g.cam.y;
    g.startx = px; g.starty = py; g.startz = pz; g.startang = a; g.startsect = g.cam.sect;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.sel.clear();
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    /**
     * @brief Handles set dirty for this part of the project.
     * @param false The false value used by this operation.
     * @return The set dirty value.
     */
    setDirty(false);
    /**
     * @brief Handles set status for this part of the project.
     * @param path File path used by this operation.
     * @return The set status value.
     */
    setStatus("Loaded %s", path);
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles save map file for this part of the project.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool saveMapFile(const char* path)
{
    if (!path || !path[0]) return false;
    /**
     * @brief Handles updatesector for this part of the project.
     * @param startx The startx value used by this operation.
     * @param starty The starty value used by this operation.
     * @param startsect The startsect value used by this operation.
     * @return The updatesector value.
     */
    updatesector(g.startx, g.starty, &g.startsect);
    char filename[MAX_PATH];
    std::strncpy(filename, path, sizeof(filename) - 1);
    /**
     * @brief Handles sizeof for this part of the project.
     * @param filename Name of the file to load or save.
     * @return The sizeof value.
     */
    filename[sizeof(filename) - 1] = 0;
    if (saveboard(filename, &g.startx, &g.starty, &g.startz, &g.startang, &g.startsect) < 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not save the map.", "Save map", MB_ICONERROR);
        return false;
    }
    g.boardPath = path;
    g.boardFromGrp = false;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.boardGrpPath.clear();
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.boardGrpEntry.clear();
    /**
     * @brief Handles set dirty for this part of the project.
     * @param false The false value used by this operation.
     * @return The set dirty value.
     */
    setDirty(false);
    /**
     * @brief Handles set status for this part of the project.
     * @param path File path used by this operation.
     * @return The set status value.
     */
    setStatus("Saved %s", path);
    return true;
}

/**
 * @brief Stores or manages the grp map entry data used by this part of the project.
 */
struct GrpMapEntry
{
    std::string name;
    std::uint32_t offset = 0;
    std::uint32_t size = 0;
};

/**
 * @brief Handles read le32 for this part of the project.
 * @param b The b value used by this operation.
 * @return The read le32 value.
 */
static std::uint32_t readLe32(const unsigned char b[4])
{
    return static_cast<std::uint32_t>(b[0]) |
        (static_cast<std::uint32_t>(b[1]) << 8) |
        (static_cast<std::uint32_t>(b[2]) << 16) |
        (static_cast<std::uint32_t>(b[3]) << 24);
}

/**
 * @brief Handles read exact for this part of the project.
 * @param f The f value used by this operation.
 * @param dst The dst value used by this operation.
 * @param bytes The bytes value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readExact(FILE* f, void* dst, size_t bytes)
{
    return std::fread(dst, 1, bytes, f) == bytes;
}

/**
 * @brief Handles has map extension for this part of the project.
 * @param name The name value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool hasMapExtension(const std::string& name)
{
    const size_t n = name.size();
    if (n < 4 || name[n - 4] != '.') return false;
    const char a = name[n - 3], b = name[n - 2], c = name[n - 1];
    return (a == 'm' || a == 'M') && (b == 'a' || b == 'A') && (c == 'p' || c == 'P');
}

/**
 * @brief Handles upper ascii for this part of the project.
 * @param s The s value used by this operation.
 * @return The upper ascii value.
 */
static std::string upperAscii(std::string s)
{
    for (char& ch : s)
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    return s;
}

/**
 * @brief Handles full path of for this part of the project.
 * @param path File path used by this operation.
 * @return The full path of value.
 */
static std::string fullPathOf(const char* path)
{
    if (!path || !path[0]) return std::string();
    char full[MAX_PATH] = {};
    DWORD n = GetFullPathNameA(path, sizeof(full), full, nullptr);
    if (n == 0 || n >= sizeof(full)) return path;
    return full;
}

/**
 * @brief Handles file exists a for this part of the project.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool fileExistsA(const char* path)
{
    if (!path || !path[0]) return false;
    DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

/**
 * @brief Handles path directory for this part of the project.
 * @param path File path used by this operation.
 * @return The path directory value.
 */
static std::string pathDirectory(const std::string& path)
{
    size_t p1 = path.find_last_of('\\');
    size_t p2 = path.find_last_of('/');
    size_t p = std::string::npos;
    if (p1 != std::string::npos && p2 != std::string::npos) p = max(p1, p2);
    else p = (p1 != std::string::npos) ? p1 : p2;
    if (p == std::string::npos) return ".";
    if (p == 0) return path.substr(0, 1);
    return path.substr(0, p);
}

/**
 * @brief Handles path join for this part of the project.
 * @param dir The dir value used by this operation.
 * @param name The name value used by this operation.
 * @return The path join value.
 */
static std::string pathJoin(const std::string& dir, const std::string& name)
{
    if (dir.empty() || dir == ".") return name;
    char last = dir[dir.size() - 1];
    if (last == '\\' || last == '/') return dir + name;
    return dir + "\\" + name;
}

/**
 * @brief Handles path base name string for this part of the project.
 * @param path File path used by this operation.
 * @return The path base name string value.
 */
static std::string pathBaseNameString(const std::string& path)
{
    size_t p1 = path.find_last_of('\\');
    size_t p2 = path.find_last_of('/');
    size_t p = std::string::npos;
    if (p1 != std::string::npos && p2 != std::string::npos) p = max(p1, p2);
    else p = (p1 != std::string::npos) ? p1 : p2;
    return p == std::string::npos ? path : path.substr(p + 1);
}

/**
 * @brief Handles force map extension for this part of the project.
 * @param s The s value used by this operation.
 * @return The force map extension value.
 */
static std::string forceMapExtension(std::string s)
{
    const std::string up = upperAscii(s);
    if (up.size() < 4 || up.substr(up.size() - 4) != ".MAP") s += ".map";
    return s;
}

/**
 * @brief Handles sanitize file name for this part of the project.
 * @param s The s value used by this operation.
 * @return The sanitize file name value.
 */
static std::string sanitizeFileName(std::string s)
{
    if (s.empty()) s = "BuildXRun.map";
    for (char& ch : s)
    {
        if (ch == '<' || ch == '>' || ch == ':' || ch == '"' || ch == '/' || ch == '\\' || ch == '|' || ch == '?' || ch == '*')
            ch = '_';
    }
    return s;
}

/**
 * @brief Handles read grp entries for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @param entries The entries value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readGrpEntries(const char* grpPath, std::vector<GrpMapEntry>& entries)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    entries.clear();
    if (!grpPath || !grpPath[0]) return false;

    FILE* f = nullptr;
    if (fopen_s(&f, grpPath, "rb") != 0 || !f) return false;

    char signature[12] = {};
    unsigned char countBytes[4] = {};
    if (!readExact(f, signature, sizeof(signature)) || !readExact(f, countBytes, sizeof(countBytes)) ||
        std::memcmp(signature, "KenSilverman", 12) != 0)
    {
        std::fclose(f);
        return false;
    }

    const std::uint32_t count = readLe32(countBytes);
    std::uint64_t dataOffset = 16ull + static_cast<std::uint64_t>(count) * 16ull;

    for (std::uint32_t i = 0; i < count; ++i)
    {
        char rawName[12] = {};
        unsigned char sizeBytes[4] = {};
        if (!readExact(f, rawName, sizeof(rawName)) || !readExact(f, sizeBytes, sizeof(sizeBytes)))
        {
            std::fclose(f);
            return false;
        }

        size_t nameLen = 0;
        while (nameLen < sizeof(rawName) && rawName[nameLen] != 0) ++nameLen;
        const std::uint32_t size = readLe32(sizeBytes);

        if (dataOffset <= 0xffffffffull)
        {
            GrpMapEntry e;
            /**
             * @brief Handles assign for this part of the project.
             * @param rawName The raw name value used by this operation.
             * @param nameLen The name len value used by this operation.
             * @return The assign value.
             */
            e.name.assign(rawName, rawName + nameLen);
            e.offset = static_cast<std::uint32_t>(dataOffset);
            e.size = size;
            /**
             * @brief Handles push_back for this part of the project.
             * @param e The e value used by this operation.
             * @return The push_back value.
             */
            entries.push_back(e);
        }
        dataOffset += size;
    }

    std::fclose(f);
    return true;
}

/**
 * @brief Handles find grp entry for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @param wantedName The wanted name value used by this operation.
 * @param out The out value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool findGrpEntry(const char* grpPath, const char* wantedName, GrpMapEntry& out)
{
    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(grpPath, entries)) return false;
    const std::string wanted = upperAscii(wantedName ? wantedName : "");
    for (const GrpMapEntry& e : entries)
    {
        if (upperAscii(e.name) == wanted)
        {
            out = e;
            return true;
        }
    }
    return false;
}

/**
 * @brief Handles read grp entry bytes for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @param entry The entry value used by this operation.
 * @param data Game data used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readGrpEntryBytes(const char* grpPath, const GrpMapEntry& entry, std::vector<unsigned char>& data)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    data.clear();
    FILE* f = nullptr;
    if (fopen_s(&f, grpPath, "rb") != 0 || !f) return false;
    if (std::fseek(f, static_cast<long>(entry.offset), SEEK_SET) != 0)
    {
        std::fclose(f);
        return false;
    }
    /**
     * @brief Handles resize for this part of the project.
     * @param size The size value used by this operation.
     * @return The resize value.
     */
    data.resize(entry.size);
    bool ok = entry.size == 0 || std::fread(data.data(), 1, entry.size, f) == entry.size;
    std::fclose(f);
    return ok;
}

/**
 * @brief Handles load palette from grp for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool loadPaletteFromGrp(const char* grpPath)
{
    GrpMapEntry palEntry;
    if (!findGrpEntry(grpPath, "PALETTE.DAT", palEntry)) return false;
    std::vector<unsigned char> bytes;
    if (!readGrpEntryBytes(grpPath, palEntry, bytes) || bytes.size() < 768) return false;
    for (int i = 0; i < 768; ++i) palette[i] = static_cast<char>(bytes[static_cast<size_t>(i)]);
    return true;
}

/**
 * @brief Handles read grp map entries for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @param maps The maps value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readGrpMapEntries(const char* grpPath, std::vector<GrpMapEntry>& maps)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    maps.clear();
    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(grpPath, entries)) return false;
    for (const GrpMapEntry& e : entries)
        if (hasMapExtension(e.name)) maps.push_back(e);
    std::sort(maps.begin(), maps.end(), [](const GrpMapEntry& a, const GrpMapEntry& b)
        {
            return upperAscii(a.name) < upperAscii(b.name);
        });
    return true;
}

/**
 * @brief Handles extract grp entry to temp for this part of the project.
 * @param grpPath The grp path value used by this operation.
 * @param entry The entry value used by this operation.
 * @param tempPath The temp path value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool extractGrpEntryToTemp(const char* grpPath, const GrpMapEntry& entry, std::string& tempPath)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    tempPath.clear();

    char tempDir[MAX_PATH] = {};
    char tempFile[MAX_PATH] = {};
    if (!GetTempPathA(sizeof(tempDir), tempDir) || !GetTempFileNameA(tempDir, "BXM", 0, tempFile))
        return false;

    HANDLE in = CreateFileA(grpPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (in == INVALID_HANDLE_VALUE)
    {
        /**
         * @brief Handles delete file a for this part of the project.
         * @param tempFile The temp file value used by this operation.
         * @return The delete file a value.
         */
        DeleteFileA(tempFile);
        return false;
    }

    HANDLE out = CreateFileA(tempFile, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY, nullptr);
    if (out == INVALID_HANDLE_VALUE)
    {
        /**
         * @brief Handles close handle for this part of the project.
         * @param in The in value used by this operation.
         * @return The close handle value.
         */
        CloseHandle(in);
        /**
         * @brief Handles delete file a for this part of the project.
         * @param tempFile The temp file value used by this operation.
         * @return The delete file a value.
         */
        DeleteFileA(tempFile);
        return false;
    }

    LARGE_INTEGER pos{};
    pos.QuadPart = entry.offset;
    bool ok = SetFilePointerEx(in, pos, nullptr, FILE_BEGIN) != 0;
    /**
     * @brief Handles buffer for this part of the project.
     * @return The buffer value.
     */
    std::vector<unsigned char> buffer(64 * 1024);
    std::uint32_t remaining = entry.size;

    while (ok && remaining > 0)
    {
        const DWORD want = static_cast<DWORD>(remaining > buffer.size() ? buffer.size() : remaining);
        DWORD got = 0;
        if (!ReadFile(in, buffer.data(), want, &got, nullptr) || got == 0)
        {
            ok = false;
            break;
        }

        DWORD wrote = 0;
        if (!WriteFile(out, buffer.data(), got, &wrote, nullptr) || wrote != got)
        {
            ok = false;
            break;
        }

        remaining -= got;
    }

    /**
     * @brief Handles close handle for this part of the project.
     * @param out The out value used by this operation.
     * @return The close handle value.
     */
    CloseHandle(out);
    /**
     * @brief Handles close handle for this part of the project.
     * @param in The in value used by this operation.
     * @return The close handle value.
     */
    CloseHandle(in);

    if (!ok)
    {
        /**
         * @brief Handles delete file a for this part of the project.
         * @param tempFile The temp file value used by this operation.
         * @return The delete file a value.
         */
        DeleteFileA(tempFile);
        return false;
    }

    tempPath = tempFile;
    return true;
}

/**
 * @brief Handles path base name for this part of the project.
 * @param path File path used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static const char* pathBaseName(const char* path)
{
    if (!path) return "";
    const char* slash1 = std::strrchr(path, '\\');
    const char* slash2 = std::strrchr(path, '/');
    const char* slash = nullptr;
    if (slash1 && slash2) slash = (slash1 > slash2) ? slash1 : slash2;
    else slash = slash1 ? slash1 : slash2;
    return slash ? slash + 1 : path;
}

/**
 * @brief Handles prompt open map from grp for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptOpenMapFromGrp()
{
    char grpFile[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "BUILD group files (*.grp)\0*.grp\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = grpFile;
    ofn.nMaxFile = sizeof(grpFile);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "grp";
    if (!GetOpenFileNameA(&ofn)) return false;

    std::vector<GrpMapEntry> maps;
    if (!readGrpMapEntries(grpFile, maps))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not read that GRP file. Make sure it is a Ken Silverman BUILD .grp file.", "Open from GRP", MB_ICONERROR);
        return false;
    }
    if (maps.empty())
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONINFORMATION The mb_iconinformation value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "That GRP file does not contain any .map entries.", "Open from GRP", MB_ICONINFORMATION);
        return false;
    }

    int choice = 0;
    if (maps.size() > 1)
    {
        std::vector<std::string> names;
        /**
         * @brief Handles reserve for this part of the project.
         * @return The reserve value.
         */
        names.reserve(maps.size());
        for (const GrpMapEntry& e : maps) names.push_back(e.name);
        if (!chooseStringIndex("Open map from GRP", "Select a map inside the GRP:", names, choice))
            return false;
    }

    std::string tempMap;
    if (!extractGrpEntryToTemp(grpFile, maps[choice], tempMap))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not extract that map from the GRP file.", "Open from GRP", MB_ICONERROR);
        return false;
    }

    const bool ok = loadMapFile(tempMap.c_str());
    /**
     * @brief Handles delete file a for this part of the project.
     * @return The delete file a value.
     */
    DeleteFileA(tempMap.c_str());
    if (!ok) return false;

    g.boardFromGrp = true;
    g.boardGrpPath = grpFile;
    g.dukeGrpPath = fullPathOf(grpFile);
    g.grpEditPath = g.dukeGrpPath;
    if (g.grpExportPath.empty()) g.grpExportPath = pathJoin(pathDirectory(g.grpEditPath), "grp_export");
    /**
     * @brief Handles update grp edit panel for this part of the project.
     * @return The update grp edit panel value.
     */
    updateGrpEditPanel();
    /**
     * @brief Handles load palette from grp for this part of the project.
     * @return The load palette from grp value.
     */
    loadPaletteFromGrp(g.dukeGrpPath.c_str());
    g.boardGrpEntry = maps[choice].name;
    g.boardPath = std::string(maps[choice].name) + " (" + pathBaseName(grpFile) + ")";
    /**
     * @brief Handles set dirty for this part of the project.
     * @param false The false value used by this operation.
     * @return The set dirty value.
     */
    setDirty(false);
    /**
     * @brief Handles update title for this part of the project.
     * @return The update title value.
     */
    updateTitle();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Loaded %s from %s", maps[choice].name.c_str(), pathBaseName(grpFile));
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles prompt open map for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptOpenMap()
{
    char file[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "BUILD maps (*.map)\0*.map\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "map";
    if (!GetOpenFileNameA(&ofn)) return false;
    return loadMapFile(file);
}

/**
 * @brief Handles prompt save map for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptSaveMap()
{
    char file[MAX_PATH] = "";
    if (!g.boardFromGrp)
        std::strncpy(file, g.boardPath.c_str(), sizeof(file) - 1);
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.boardGrpEntry.empty())
        std::strncpy(file, g.boardGrpEntry.c_str(), sizeof(file) - 1);
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "BUILD maps (*.map)\0*.map\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "map";
    if (!GetSaveFileNameA(&ofn)) return false;
    return saveMapFile(file);
}

/**
 * @brief Handles insert point on wall for this part of the project.
 * @param wi The wi value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool insertPointOnWall(short wi, long x, long y)
{
    if (wi < 0 || wi >= numwalls || numwalls >= MAXWALLS - 1) return false;
    const short sect = ownerSectorOfWall(wi);
    if (sect < 0) return false;

    const short insertAt = static_cast<short>(wi + 1);
    const short oldPoint2 = wall[wi].point2;

    for (int i = numwalls; i > insertAt; --i)
        wall[i] = wall[i - 1];

    for (short s = 0; s < numsectors; ++s)
    {
        if (sector[s].wallptr >= insertAt) sector[s].wallptr++;
    }
    sector[sect].wallnum++;

    for (short i = 0; i <= numwalls; ++i)
    {
        if (i == insertAt) continue;
        if (wall[i].point2 >= insertAt) wall[i].point2++;
        if (wall[i].nextwall >= insertAt) wall[i].nextwall++;
    }

    wall[insertAt] = wall[wi];
    wall[insertAt].x = x;
    wall[insertAt].y = y;
    wall[insertAt].point2 = static_cast<short>(oldPoint2 >= insertAt ? oldPoint2 + 1 : oldPoint2);
    wall[insertAt].nextwall = -1;
    wall[insertAt].nextsector = -1;
    wall[wi].point2 = insertAt;
    ++numwalls;

    /**
     * @brief Handles fix wall repeat for this part of the project.
     * @param wi The wi value used by this operation.
     * @return The fix wall repeat value.
     */
    fixWallRepeat(wi);
    /**
     * @brief Handles fix wall repeat for this part of the project.
     * @param insertAt The insert at value used by this operation.
     * @return The fix wall repeat value.
     */
    fixWallRepeat(insertAt);
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles delete point for this part of the project.
 * @param wi The wi value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool deletePoint(short wi)
{
    if (wi < 0 || wi >= numwalls) return false;
    const short sect = ownerSectorOfWall(wi);
    if (sect < 0 || sector[sect].wallnum <= 3) return false;

    short prev = -1;
    const int start = sector[sect].wallptr;
    const int end = start + sector[sect].wallnum;
    for (int i = start; i < end; ++i)
    {
        if (wall[i].point2 == wi) { prev = static_cast<short>(i); break; }
    }
    if (prev < 0) return false;

    const short next = wall[wi].point2;
    wall[prev].point2 = next;

    for (int i = wi; i < numwalls - 1; ++i)
        wall[i] = wall[i + 1];

    --numwalls;
    sector[sect].wallnum--;

    for (short s = 0; s < numsectors; ++s)
        if (sector[s].wallptr > wi) sector[s].wallptr--;

    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].point2 > wi) wall[i].point2--;
        /**
         * @brief Handles if for this part of the project.
         * @param point2 The point2 value used by this operation.
         * @return The if value.
         */
        else if (wall[i].point2 == wi) wall[i].point2 = static_cast<short>(next > wi ? next - 1 : next);
        if (wall[i].nextwall >= wi) wall[i].nextwall = -1;
        wall[i].nextsector = -1;
    }

    /**
     * @brief Handles fix wall repeat for this part of the project.
     * @param prev The prev value used by this operation.
     * @return The fix wall repeat value.
     */
    fixWallRepeat(prev > wi ? prev - 1 : prev);
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.sel.clear();
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}


/**
 * @brief Handles rebuild sprite lists keeping sprites for this part of the project.
 */
static void rebuildSpriteListsKeepingSprites()
{
    std::array<spritetype, MAXSPRITES> oldSprites;
    for (int i = 0; i < MAXSPRITES; ++i) oldSprites[i] = sprite[i];

    for (int i = 0; i <= MAXSECTORS; ++i) headspritesect[i] = -1;
    for (int i = 0; i <= MAXSTATUS; ++i) headspritestat[i] = -1;
    for (int i = 0; i < MAXSPRITES; ++i)
    {
        prevspritesect[i] = nextspritesect[i] = -1;
        prevspritestat[i] = nextspritestat[i] = -1;
        sprite[i] = oldSprites[i];
    }

    auto linkSect = [](short i, short sect)
        {
            prevspritesect[i] = -1;
            nextspritesect[i] = headspritesect[sect];
            if (headspritesect[sect] >= 0) prevspritesect[headspritesect[sect]] = i;
            headspritesect[sect] = i;
        };
    auto linkStat = [](short i, short stat)
        {
            prevspritestat[i] = -1;
            nextspritestat[i] = headspritestat[stat];
            if (headspritestat[stat] >= 0) prevspritestat[headspritestat[stat]] = i;
            headspritestat[stat] = i;
        };

    for (short i = 0; i < MAXSPRITES; ++i)
    {
        bool active = sprite[i].sectnum >= 0 && sprite[i].sectnum < numsectors &&
            sprite[i].statnum >= 0 && sprite[i].statnum < MAXSTATUS;
        if (active)
        {
            /**
             * @brief Handles link sect for this part of the project.
             * @param i The i value used by this operation.
             * @param sectnum The sectnum value used by this operation.
             * @return The link sect value.
             */
            linkSect(i, sprite[i].sectnum);
            /**
             * @brief Handles link stat for this part of the project.
             * @param i The i value used by this operation.
             * @param statnum The statnum value used by this operation.
             * @return The link stat value.
             */
            linkStat(i, sprite[i].statnum);
        }
        else
        {
            sprite[i].sectnum = MAXSECTORS;
            sprite[i].statnum = MAXSTATUS;
            /**
             * @brief Handles link sect for this part of the project.
             * @param i The i value used by this operation.
             * @param MAXSECTORS The maxsectors value used by this operation.
             * @return The link sect value.
             */
            linkSect(i, MAXSECTORS);
            /**
             * @brief Handles link stat for this part of the project.
             * @param i The i value used by this operation.
             * @param MAXSTATUS The maxstatus value used by this operation.
             * @return The link stat value.
             */
            linkStat(i, MAXSTATUS);
        }
    }
}

/**
 * @brief Handles delete sector for this part of the project.
 * @param sect The sect value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool deleteSector(short sect)
{
    if (sect < 0 || sect >= numsectors) return false;
    const int start = sector[sect].wallptr;
    const int count = sector[sect].wallnum;
    if (start < 0 || count <= 0 || start + count > numwalls) return false;

    for (short spr = headspritesect[sect]; spr >= 0; )
    {
        short next = nextspritesect[spr];
        /**
         * @brief Handles deletesprite for this part of the project.
         * @param spr The spr value used by this operation.
         * @return The deletesprite value.
         */
        deletesprite(spr);
        spr = next;
    }

    for (int i = start; i + count < numwalls; ++i)
        wall[i] = wall[i + count];
    numwalls = static_cast<short>(numwalls - count);

    for (short s = sect; s < numsectors - 1; ++s)
        sector[s] = sector[s + 1];
    --numsectors;

    for (short s = 0; s < numsectors; ++s)
        if (sector[s].wallptr > start) sector[s].wallptr = static_cast<short>(sector[s].wallptr - count);

    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].point2 >= start + count) wall[i].point2 = static_cast<short>(wall[i].point2 - count);
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if (wall[i].point2 >= start) wall[i].point2 = i;
        wall[i].nextwall = -1;
        wall[i].nextsector = -1;
    }

    for (short s = 0; s < MAXSPRITES; ++s)
    {
        if (sprite[s].sectnum == sect) deletesprite(s);
        /**
         * @brief Handles if for this part of the project.
         * @param MAXSECTORS The maxsectors value used by this operation.
         * @return The if value.
         */
        else if (sprite[s].sectnum > sect && sprite[s].sectnum < MAXSECTORS) sprite[s].sectnum--;
    }

    /**
     * @brief Handles rebuild sprite lists keeping sprites for this part of the project.
     * @return The rebuild sprite lists keeping sprites value.
     */
    rebuildSpriteListsKeepingSprites();
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.sel.clear();
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles move joined point for this part of the project.
 * @param wi The wi value used by this operation.
 * @param nx The nx value used by this operation.
 * @param ny The ny value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool moveJoinedPoint(short wi, long nx, long ny)
{
    if (wi < 0 || wi >= numwalls) return false;
    const long ox = wall[wi].x;
    const long oy = wall[wi].y;
    /**
     * @brief Handles snap point for this part of the project.
     * @param nx The nx value used by this operation.
     * @param ny The ny value used by this operation.
     * @return The snap point value.
     */
    snapPoint(nx, ny);
    if (nx == ox && ny == oy) return false;

    bool changed = false;
    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].x == ox && wall[i].y == oy)
        {
            wall[i].x = nx;
            wall[i].y = ny;
            changed = true;
        }
    }

    if (changed)
    {
        g.dragPointMoved = true;
        /**
         * @brief Handles mark dirty during drag for this part of the project.
         * @return The mark dirty during drag value.
         */
        markDirtyDuringDrag();
    }
    return changed;
}

/**
 * @brief Handles finalize point drag for this part of the project.
 */
static void finalizePointDrag()
{
    if (!g.dragPointMoved) return;

    // Wall lengths and red-wall joins only need to be recalculated once after
    // the user releases the mouse. Doing this during every WM_MOUSEMOVE made
    // large maps feel extremely slow.
    for (short i = 0; i < numwalls; ++i) fixWallRepeat(i);
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Point moved.");
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
}

/**
 * @brief Handles commit drawn sector for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool commitDrawnSector()
{
    if (!g.drawingSector || g.drawPts.size() < 3) return false;
    if (numsectors >= MAXSECTORS || numwalls + static_cast<int>(g.drawPts.size()) >= MAXWALLS)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "The map has reached the BUILD sector/wall limit.", "Sector drawing", MB_ICONERROR);
        return false;
    }

    // Remove duplicate closing point if present.
    if (g.drawPts.size() >= 2)
    {
        POINT a = g.drawPts.front();
        POINT b = g.drawPts.back();
        if (a.x == b.x && a.y == b.y) g.drawPts.pop_back();
    }
    if (g.drawPts.size() < 3) return false;

    // BUILD outer loops are expected in a consistent order. Use positive signed
    // area in the editor's y-down view, matching the default square above.
    long long area = 0;
    for (size_t i = 0, j = g.drawPts.size() - 1; i < g.drawPts.size(); j = i++)
        area += static_cast<long long>(g.drawPts[j].x) * g.drawPts[i].y - static_cast<long long>(g.drawPts[i].x) * g.drawPts[j].y;
    if (area < 0) std::reverse(g.drawPts.begin(), g.drawPts.end());

    const short newSect = numsectors;
    const short firstWall = numwalls;
    const short n = static_cast<short>(g.drawPts.size());

    sectortype templ{};
    if (g.sel.sector >= 0 && g.sel.sector < numsectors)
        templ = sector[g.sel.sector];
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (numsectors > 0)
        templ = sector[0];
    else
    {
        templ.ceilingz = -32768;
        templ.floorz = 32768;
        templ.ceilingpicnum = 0;
        templ.floorpicnum = 0;
        templ.extra = -1;
    }
    templ.wallptr = firstWall;
    templ.wallnum = n;
    templ.extra = -1;
    sector[newSect] = templ;

    for (short i = 0; i < n; ++i)
    {
        walltype w{};
        w.x = g.drawPts[i].x;
        w.y = g.drawPts[i].y;
        w.point2 = static_cast<short>(firstWall + ((i + 1) % n));
        w.nextwall = -1;
        w.nextsector = -1;
        w.picnum = g.selectedTile;
        w.overpicnum = g.selectedTile;
        w.shade = 0;
        w.pal = 0;
        w.xrepeat = 8;
        w.yrepeat = 8;
        w.extra = -1;
        wall[firstWall + i] = w;
    }

    ++numsectors;
    numwalls = static_cast<short>(numwalls + n);
    for (short i = firstWall; i < numwalls; ++i) fixWallRepeat(i);
    /**
     * @brief Handles rebuild sector links for this part of the project.
     * @return The rebuild sector links value.
     */
    rebuildSectorLinks();
    g.drawingSector = false;
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    g.drawPts.clear();
    g.sel.stat = SS_FLOOR;
    g.sel.sector = newSect;
    g.sel.wall = firstWall;
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles set status for this part of the project.
     * @param newSect The new sect value used by this operation.
     * @return The set status value.
     */
    setStatus("Sector %d created.", newSect);
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles nearest point at screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @return The nearest point at screen value.
 */
static short nearestPointAtScreen(HWND hwnd, int sx, int sy)
{
    // Hit-test vertices in screen space, not snapped map space.  On large maps
    // and off-grid geometry, snapping the mouse before testing can move the
    // test point far enough away that dragging never starts.
    const double th2 = 12.0 * 12.0;
    double best = th2;
    short bestWall = -1;

    for (short i = 0; i < numwalls; ++i)
    {
        int vx = 0, vy = 0;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param vx The vx value used by this operation.
         * @param vy The vy value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[i].x, wall[i].y, vx, vy);
        const double d = dist2(sx, sy, vx, vy);
        if (d < best)
        {
            best = d;
            bestWall = i;
        }
    }
    return bestWall;
}

/**
 * @brief Handles nearest sprite at screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @return The nearest sprite at screen value.
 */
static short nearestSpriteAtScreen(HWND hwnd, int sx, int sy)
{
    // Sprites are small crosses in the 2D view; give them a generous click
    // target and let them win over nearby sector/wall hits. This fixes the
    // common editor problem where clicks on sprites fall through to floors.
    const double th2 = 22.0 * 22.0;
    double best = th2;
    short bestSprite = -1;

    for (short i = 0; i < MAXSPRITES; ++i)
    {
        if (sprite[i].statnum < 0 || sprite[i].statnum >= MAXSTATUS ||
            sprite[i].sectnum < 0 || sprite[i].sectnum >= MAXSECTORS) continue;

        int vx = 0, vy = 0;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param vx The vx value used by this operation.
         * @param vy The vy value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, sprite[i].x, sprite[i].y, vx, vy);
        const double d = dist2(sx, sy, vx, vy);
        if (d < best)
        {
            best = d;
            bestSprite = i;
        }
    }
    return bestSprite;
}

/**
 * @brief Handles nearest line at screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @param bestT The best t value used by this operation.
 * @return The nearest line at screen value.
 */
static short nearestLineAtScreen(HWND hwnd, int sx, int sy, double* bestT = nullptr)
{
    const double th2 = 7.0 * 7.0;
    double best = th2;
    double t = 0.0;
    short bestWall = -1;

    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].point2 < 0 || wall[i].point2 >= numwalls) continue;

        int ax = 0, ay = 0, bx = 0, by = 0;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param ax The ax value used by this operation.
         * @param ay The ay value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[i].x, wall[i].y, ax, ay);
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param bx The bx value used by this operation.
         * @param by The by value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[wall[i].point2].x, wall[wall[i].point2].y, bx, by);

        double localT = 0.0;
        const double d = pointSegmentDistance2(sx, sy, ax, ay, bx, by, &localT);
        if (d < best)
        {
            best = d;
            t = localT;
            bestWall = i;
        }
    }

    if (bestT) *bestT = t;
    return bestWall;
}

/**
 * @brief Handles pick2 d at screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @param mx The mx value used by this operation.
 * @param my The my value used by this operation.
 * @return The pick2 d at screen value.
 */
static Selection pick2DAtScreen(HWND hwnd, int sx, int sy, long mx, long my)
{
    Selection s;

    short spr = nearestSpriteAtScreen(hwnd, sx, sy);
    if (spr >= 0)
    {
        s.stat = SS_SPRITE;
        s.wall = spr;
        s.sector = sprite[spr].sectnum;
        return s;
    }

    short line = nearestLineAtScreen(hwnd, sx, sy);
    if (line >= 0)
    {
        s.stat = (wall[line].cstat & 16) ? SS_MASKED_WALL : SS_WALL;
        s.wall = line;
        s.sector = ownerSectorOfWall(line);
        return s;
    }

    for (short i = 0; i < numsectors; ++i)
    {
        if (inside(mx, my, i) == 1)
        {
            s.stat = SS_FLOOR;
            s.sector = i;
            s.wall = sector[i].wallptr;
            return s;
        }
    }
    return s;
}

/**
 * @brief Handles sync engine search globals for this part of the project.
 * @param s The s value used by this operation.
 */
static void syncEngineSearchGlobals(const Selection& s)
{
    searchstat = static_cast<short>(s.stat);
    searchsector = s.sector;
    searchwall = s.wall;
    /**
     * @brief Handles update inspector for this part of the project.
     * @return The update inspector value.
     */
    updateInspector();
}

// -----------------------------------------------------------------------------
// Selection property helpers.
// -----------------------------------------------------------------------------
/**
 * @brief Handles get selected pic for this part of the project.
 * @return The get selected pic value.
 */
static short getSelectedPic()
{
    if (!g.sel.valid()) return g.selectedTile;
    switch (g.sel.stat)
    {
    case SS_WALL: return wall[g.sel.wall].picnum;
    case SS_MASKED_WALL: return wall[g.sel.wall].overpicnum;
    case SS_CEILING: return sector[g.sel.sector].ceilingpicnum;
    case SS_FLOOR: return sector[g.sel.sector].floorpicnum;
    case SS_SPRITE: return sprite[g.sel.wall].picnum;
    default: return g.selectedTile;
    }
}

/**
 * @brief Handles set selected pic for this part of the project.
 * @param pic The pic value used by this operation.
 */
static void setSelectedPic(short pic)
{
    if (!g.sel.valid() || pic < 0 || pic >= MAXTILES) return;
    switch (g.sel.stat)
    {
    case SS_WALL:
        wall[g.sel.wall].picnum = pic;
        /**
         * @brief Handles fix wall repeat for this part of the project.
         * @param wall The wall value used by this operation.
         * @return The fix wall repeat value.
         */
        fixWallRepeat(g.sel.wall);
        break;
    case SS_MASKED_WALL:
        wall[g.sel.wall].overpicnum = pic;
        if (wall[g.sel.wall].nextwall >= 0) wall[wall[g.sel.wall].nextwall].overpicnum = pic;
        break;
    case SS_CEILING:
        sector[g.sel.sector].ceilingpicnum = pic;
        break;
    case SS_FLOOR:
        sector[g.sel.sector].floorpicnum = pic;
        break;
    case SS_SPRITE:
        sprite[g.sel.wall].picnum = pic;
        break;
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles update inspector for this part of the project.
     * @return The update inspector value.
     */
    updateInspector();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
}

/**
 * @brief Handles selected sector valid for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool selectedSectorValid()
{
    return g.sel.sector >= 0 && g.sel.sector < numsectors;
}

/**
 * @brief Handles selected surface valid for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool selectedSurfaceValid()
{
    if (!g.sel.valid()) return false;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
        return g.sel.wall >= 0 && g.sel.wall < numwalls;
    case SS_CEILING:
    case SS_FLOOR:
        return selectedSectorValid();
    case SS_SPRITE:
        return g.sel.wall >= 0 && g.sel.wall < MAXSPRITES &&
            sprite[g.sel.wall].statnum >= 0 && sprite[g.sel.wall].statnum < MAXSTATUS &&
            sprite[g.sel.wall].sectnum >= 0 && sprite[g.sel.wall].sectnum < MAXSECTORS;
    default:
        return false;
    }
}

/**
 * @brief Handles selected sprite valid for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool selectedSpriteValid()
{
    return g.sel.stat == SS_SPRITE &&
        g.sel.wall >= 0 && g.sel.wall < MAXSPRITES &&
        sprite[g.sel.wall].statnum >= 0 && sprite[g.sel.wall].statnum < MAXSTATUS &&
        sprite[g.sel.wall].sectnum >= 0 && sprite[g.sel.wall].sectnum < MAXSECTORS;
}

/**
 * @brief Handles selected surface name for this part of the project.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static const char* selectedSurfaceName()
{
    switch (g.sel.stat)
    {
    case SS_WALL: return "Wall";
    case SS_MASKED_WALL: return "Masked wall";
    case SS_CEILING: return "Ceiling";
    case SS_FLOOR: return "Floor/Sector";
    case SS_SPRITE: return "Sprite";
    default: return "No surface";
    }
}

/**
 * @brief Handles get selected shade value for this part of the project.
 * @return The get selected shade value value.
 */
static int getSelectedShadeValue()
{
    if (!selectedSurfaceValid()) return 0;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL: return wall[g.sel.wall].shade;
    case SS_CEILING: return sector[g.sel.sector].ceilingshade;
    case SS_FLOOR: return sector[g.sel.sector].floorshade;
    case SS_SPRITE: return sprite[g.sel.wall].shade;
    default: return 0;
    }
}

/**
 * @brief Handles get selected pal value for this part of the project.
 * @return The get selected pal value value.
 */
static int getSelectedPalValue()
{
    if (!selectedSurfaceValid()) return 0;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL: return static_cast<unsigned char>(wall[g.sel.wall].pal);
    case SS_CEILING: return static_cast<unsigned char>(sector[g.sel.sector].ceilingpal);
    case SS_FLOOR: return static_cast<unsigned char>(sector[g.sel.sector].floorpal);
    case SS_SPRITE: return static_cast<unsigned char>(sprite[g.sel.wall].pal);
    default: return 0;
    }
}

/**
 * @brief Handles set selected pic direct for this part of the project.
 * @param pic The pic value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool setSelectedPicDirect(short pic)
{
    if (!selectedSurfaceValid() || pic < 0 || pic >= MAXTILES) return false;
    bool changed = false;
    switch (g.sel.stat)
    {
    case SS_WALL:
        changed = wall[g.sel.wall].picnum != pic;
        wall[g.sel.wall].picnum = pic;
        if (changed) fixWallRepeat(g.sel.wall);
        break;
    case SS_MASKED_WALL:
        changed = wall[g.sel.wall].overpicnum != pic;
        wall[g.sel.wall].overpicnum = pic;
        if (wall[g.sel.wall].nextwall >= 0)
        {
            changed = changed || wall[wall[g.sel.wall].nextwall].overpicnum != pic;
            wall[wall[g.sel.wall].nextwall].overpicnum = pic;
        }
        break;
    case SS_CEILING:
        changed = sector[g.sel.sector].ceilingpicnum != pic;
        sector[g.sel.sector].ceilingpicnum = pic;
        break;
    case SS_FLOOR:
        changed = sector[g.sel.sector].floorpicnum != pic;
        sector[g.sel.sector].floorpicnum = pic;
        break;
    case SS_SPRITE:
        changed = sprite[g.sel.wall].picnum != pic;
        sprite[g.sel.wall].picnum = pic;
        break;
    }
    return changed;
}

/**
 * @brief Handles set selected shade direct for this part of the project.
 * @param shade The shade value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool setSelectedShadeDirect(int shade)
{
    if (!selectedSurfaceValid()) return false;
    const signed char v = static_cast<signed char>(clamp_int(shade, -128, 127));
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
        if (wall[g.sel.wall].shade == v) return false;
        wall[g.sel.wall].shade = v;
        return true;
    case SS_CEILING:
        if (sector[g.sel.sector].ceilingshade == v) return false;
        sector[g.sel.sector].ceilingshade = v;
        return true;
    case SS_FLOOR:
        if (sector[g.sel.sector].floorshade == v) return false;
        sector[g.sel.sector].floorshade = v;
        return true;
    case SS_SPRITE:
        if (sprite[g.sel.wall].shade == v) return false;
        sprite[g.sel.wall].shade = v;
        return true;
    default:
        return false;
    }
}

/**
 * @brief Handles set selected pal direct for this part of the project.
 * @param palnum The palnum value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool setSelectedPalDirect(int palnum)
{
    if (!selectedSurfaceValid()) return false;
    const char v = static_cast<char>(clamp_int(palnum, 0, 255));
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
        if (wall[g.sel.wall].pal == v) return false;
        wall[g.sel.wall].pal = v;
        return true;
    case SS_CEILING:
        if (sector[g.sel.sector].ceilingpal == v) return false;
        sector[g.sel.sector].ceilingpal = v;
        return true;
    case SS_FLOOR:
        if (sector[g.sel.sector].floorpal == v) return false;
        sector[g.sel.sector].floorpal = v;
        return true;
    case SS_SPRITE:
        if (sprite[g.sel.wall].pal == v) return false;
        sprite[g.sel.wall].pal = v;
        return true;
    default:
        return false;
    }
}

/**
 * @brief Handles copy props for this part of the project.
 */
static void copyProps()
{
    if (!g.sel.valid()) return;
    CopiedProps c;
    c.valid = true;
    c.stat = g.sel.stat;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
    {
        walltype& w = wall[g.sel.wall];
        c.picnum = (g.sel.stat == SS_MASKED_WALL) ? w.overpicnum : w.picnum;
        c.cstat = w.cstat;
        c.lotag = w.lotag;
        c.hitag = w.hitag;
        c.extra = w.extra;
        c.shade = w.shade;
        c.pal = w.pal;
        c.xrepeat = static_cast<unsigned char>(w.xrepeat);
        c.yrepeat = static_cast<unsigned char>(w.yrepeat);
        c.xpanning = w.xpanning;
        c.ypanning = w.ypanning;
        break;
    }
    case SS_CEILING:
    case SS_FLOOR:
    {
        sectortype& s = sector[g.sel.sector];
        const bool ceil = (g.sel.stat == SS_CEILING);
        c.picnum = ceil ? s.ceilingpicnum : s.floorpicnum;
        c.cstat = ceil ? s.ceilingstat : s.floorstat;
        c.lotag = s.lotag;
        c.hitag = s.hitag;
        c.extra = s.extra;
        c.shade = ceil ? s.ceilingshade : s.floorshade;
        c.pal = ceil ? s.ceilingpal : s.floorpal;
        c.visibility = s.visibility;
        c.xpanning = ceil ? s.ceilingxpanning : s.floorxpanning;
        c.ypanning = ceil ? s.ceilingypanning : s.floorypanning;
        break;
    }
    case SS_SPRITE:
    {
        spritetype& sp = sprite[g.sel.wall];
        c.picnum = sp.picnum;
        c.cstat = sp.cstat;
        c.lotag = sp.lotag;
        c.hitag = sp.hitag;
        c.extra = sp.extra;
        c.shade = sp.shade;
        c.pal = sp.pal;
        c.xrepeat = sp.xrepeat;
        c.yrepeat = sp.yrepeat;
        break;
    }
    }
    g.clip = c;
    g.selectedTile = c.picnum;
    /**
     * @brief Handles center texture bar on selected for this part of the project.
     * @return The center texture bar on selected value.
     */
    centerTextureBarOnSelected();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Copied properties from selection.");
}

/**
 * @brief Handles paste props for this part of the project.
 */
static void pasteProps()
{
    if (!g.clip.valid || !g.sel.valid()) return;
    const CopiedProps& c = g.clip;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
    {
        walltype& w = wall[g.sel.wall];
        if (g.sel.stat == SS_MASKED_WALL) w.overpicnum = c.picnum; else w.picnum = c.picnum;
        w.cstat = c.cstat;
        w.lotag = c.lotag;
        w.hitag = c.hitag;
        w.extra = c.extra;
        w.shade = c.shade;
        w.pal = c.pal;
        w.xrepeat = static_cast<char>(c.xrepeat);
        w.yrepeat = static_cast<char>(c.yrepeat);
        w.xpanning = c.xpanning;
        w.ypanning = c.ypanning;
        break;
    }
    case SS_CEILING:
    case SS_FLOOR:
    {
        sectortype& s = sector[g.sel.sector];
        if (g.sel.stat == SS_CEILING)
        {
            s.ceilingpicnum = c.picnum;
            s.ceilingstat = c.cstat;
            s.ceilingshade = c.shade;
            s.ceilingpal = c.pal;
            s.ceilingxpanning = c.xpanning;
            s.ceilingypanning = c.ypanning;
        }
        else
        {
            s.floorpicnum = c.picnum;
            s.floorstat = c.cstat;
            s.floorshade = c.shade;
            s.floorpal = c.pal;
            s.floorxpanning = c.xpanning;
            s.floorypanning = c.ypanning;
        }
        s.visibility = c.visibility;
        s.lotag = c.lotag;
        s.hitag = c.hitag;
        s.extra = c.extra;
        break;
    }
    case SS_SPRITE:
    {
        spritetype& sp = sprite[g.sel.wall];
        sp.picnum = c.picnum;
        sp.cstat = c.cstat;
        sp.lotag = c.lotag;
        sp.hitag = c.hitag;
        sp.extra = c.extra;
        sp.shade = c.shade;
        sp.pal = c.pal;
        sp.xrepeat = c.xrepeat;
        sp.yrepeat = c.yrepeat;
        break;
    }
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles update inspector for this part of the project.
     * @return The update inspector value.
     */
    updateInspector();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Pasted properties to selection.");
}

/**
 * @brief Handles apply selected texture for this part of the project.
 */
static void applySelectedTexture()
{
    /**
     * @brief Handles set selected pic for this part of the project.
     * @param selectedTile The selected tile value used by this operation.
     * @return The set selected pic value.
     */
    setSelectedPic(g.selectedTile);
    /**
     * @brief Handles set status for this part of the project.
     * @param selectedTile The selected tile value used by this operation.
     * @return The set status value.
     */
    setStatus("Applied tile %d.", g.selectedTile);
}

/**
 * @brief Handles shade selection for this part of the project.
 * @param delta The delta value used by this operation.
 */
static void shadeSelection(int delta)
{
    if (!g.sel.valid()) return;
    switch (g.sel.stat)
    {
    case SS_WALL:
    case SS_MASKED_WALL:
        wall[g.sel.wall].shade = static_cast<signed char>(clamp_int(wall[g.sel.wall].shade + delta, -128, 127));
        break;
    case SS_CEILING:
        sector[g.sel.sector].ceilingshade = static_cast<signed char>(clamp_int(sector[g.sel.sector].ceilingshade + delta, -128, 127));
        break;
    case SS_FLOOR:
        sector[g.sel.sector].floorshade = static_cast<signed char>(clamp_int(sector[g.sel.sector].floorshade + delta, -128, 127));
        break;
    case SS_SPRITE:
        sprite[g.sel.wall].shade = static_cast<signed char>(clamp_int(sprite[g.sel.wall].shade + delta, -128, 127));
        break;
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); updateInspector(); refreshAllViews();
}

/**
 * @brief Handles z adjust selection for this part of the project.
 * @param dz The dz value used by this operation.
 */
static void zAdjustSelection(long dz)
{
    if (!g.sel.valid()) return;
    switch (g.sel.stat)
    {
    case SS_CEILING:
        sector[g.sel.sector].ceilingz += dz;
        break;
    case SS_FLOOR:
        sector[g.sel.sector].floorz += dz;
        break;
    case SS_SPRITE:
        sprite[g.sel.wall].z += dz;
        /**
         * @brief Handles setsprite for this part of the project.
         * @param wall The wall value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param z The z value used by this operation.
         * @return The setsprite value.
         */
        setsprite(g.sel.wall, sprite[g.sel.wall].x, sprite[g.sel.wall].y, sprite[g.sel.wall].z);
        g.sel.sector = sprite[g.sel.wall].sectnum;
        break;
    case SS_WALL:
    case SS_MASKED_WALL:
        sector[g.sel.sector].ceilingz += dz;
        sector[g.sel.sector].floorz += dz;
        break;
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); updateInspector(); refreshAllViews();
}

/**
 * @brief Handles toggle blocking for this part of the project.
 */
static void toggleBlocking()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_SPRITE)
    {
        spritetype& sp = sprite[g.sel.wall];
        sp.cstat ^= 1;
        sp.cstat &= ~256;
        sp.cstat |= ((sp.cstat & 1) << 8);
    }
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (g.sel.wall >= 0)
    {
        walltype& w = wall[g.sel.wall];
        w.cstat ^= 1;
        w.cstat &= ~64;
        if (w.nextwall >= 0)
        {
            wall[w.nextwall].cstat &= ~(1 | 64);
            wall[w.nextwall].cstat |= (w.cstat & 1);
        }
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); refreshAllViews();
}

/**
 * @brief Handles toggle one way for this part of the project.
 */
static void toggleOneWay()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_SPRITE) sprite[g.sel.wall].cstat ^= 64;
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (g.sel.wall >= 0) wall[g.sel.wall].cstat ^= 32;
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); refreshAllViews();
}

/**
 * @brief Handles toggle masked for this part of the project.
 */
static void toggleMasked()
{
    if (!g.sel.valid() || g.sel.stat == SS_SPRITE || g.sel.wall < 0) return;
    walltype& w = wall[g.sel.wall];
    if (w.nextwall < 0) return;
    w.cstat ^= 16;
    if (w.cstat & 16)
    {
        w.cstat &= ~8;
        wall[w.nextwall].cstat |= 8 | 16;
        wall[w.nextwall].overpicnum = w.overpicnum;
    }
    else
    {
        w.cstat &= ~8;
        wall[w.nextwall].cstat &= ~(8 | 16);
    }
    w.cstat &= ~32;
    wall[w.nextwall].cstat &= ~32;
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); refreshAllViews();
}

/**
 * @brief Handles toggle translucent for this part of the project.
 */
static void toggleTranslucent()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_SPRITE)
    {
        spritetype& sp = sprite[g.sel.wall];
        if ((sp.cstat & 2) == 0) sp.cstat |= 2;
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if ((sp.cstat & 512) == 0) sp.cstat |= 512;
        else sp.cstat &= ~(2 | 512);
    }
    /**
     * @brief Handles if for this part of the project.
     * @param stat The stat value used by this operation.
     * @return The if value.
     */
    else if (g.sel.stat == SS_MASKED_WALL || g.sel.stat == SS_WALL)
    {
        walltype& w = wall[g.sel.wall];
        if ((w.cstat & 128) == 0) w.cstat |= 128;
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if ((w.cstat & 512) == 0) w.cstat |= 512;
        else w.cstat &= ~(128 | 512);
        if (w.nextwall >= 0)
        {
            wall[w.nextwall].cstat &= ~(128 | 512);
            wall[w.nextwall].cstat |= (w.cstat & (128 | 512));
        }
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); refreshAllViews();
}

/**
 * @brief Handles toggle parallax for this part of the project.
 */
static void toggleParallax()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_CEILING || g.sel.stat == SS_WALL || g.sel.stat == SS_MASKED_WALL)
        sector[g.sel.sector].ceilingstat ^= 1;
    /**
     * @brief Handles if for this part of the project.
     * @param stat The stat value used by this operation.
     * @return The if value.
     */
    else if (g.sel.stat == SS_FLOOR)
        sector[g.sel.sector].floorstat ^= 1;
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); refreshAllViews();
}

/**
 * @brief Handles edit properties for this part of the project.
 */
static void editProperties()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_WALL || g.sel.stat == SS_MASKED_WALL)
    {
        walltype& w = wall[g.sel.wall];
        long v = (g.sel.stat == SS_MASKED_WALL) ? w.overpicnum : w.picnum;
        if (promptLong("Wall properties", "Picture tile:", v, 0, MAXTILES - 1)) { if (g.sel.stat == SS_MASKED_WALL) w.overpicnum = static_cast<short>(v); else w.picnum = static_cast<short>(v); }
        v = w.lotag; if (promptLong("Wall properties", "Lo-tag:", v, -32768, 65535)) w.lotag = static_cast<short>(v);
        v = w.hitag; if (promptLong("Wall properties", "Hi-tag:", v, -32768, 65535)) w.hitag = static_cast<short>(v);
        v = w.cstat; if (promptLong("Wall properties", "Cstat:", v, 0, 65535)) w.cstat = static_cast<short>(v);
        v = w.pal; if (promptLong("Wall properties", "Palette:", v, 0, 255)) w.pal = static_cast<char>(v);
    }
    /**
     * @brief Handles if for this part of the project.
     * @param stat The stat value used by this operation.
     * @return The if value.
     */
    else if (g.sel.stat == SS_CEILING || g.sel.stat == SS_FLOOR)
    {
        sectortype& s = sector[g.sel.sector];
        const bool ceil = g.sel.stat == SS_CEILING;
        long v = ceil ? s.ceilingpicnum : s.floorpicnum;
        if (promptLong("Sector properties", ceil ? "Ceiling tile:" : "Floor tile:", v, 0, MAXTILES - 1)) { if (ceil) s.ceilingpicnum = static_cast<short>(v); else s.floorpicnum = static_cast<short>(v); }
        v = s.lotag; if (promptLong("Sector properties", "Lo-tag:", v, -32768, 65535)) s.lotag = static_cast<short>(v);
        v = s.hitag; if (promptLong("Sector properties", "Hi-tag:", v, -32768, 65535)) s.hitag = static_cast<short>(v);
        v = ceil ? s.ceilingstat : s.floorstat; if (promptLong("Sector properties", ceil ? "Ceiling stat:" : "Floor stat:", v, 0, 65535)) { if (ceil) s.ceilingstat = static_cast<short>(v); else s.floorstat = static_cast<short>(v); }
        v = ceil ? s.ceilingpal : s.floorpal; if (promptLong("Sector properties", ceil ? "Ceiling palette:" : "Floor palette:", v, 0, 255)) { if (ceil) s.ceilingpal = static_cast<char>(v); else s.floorpal = static_cast<char>(v); }
    }
    /**
     * @brief Handles if for this part of the project.
     * @param stat The stat value used by this operation.
     * @return The if value.
     */
    else if (g.sel.stat == SS_SPRITE)
    {
        spritetype& sp = sprite[g.sel.wall];
        long v = sp.picnum; if (promptLong("Sprite properties", "Picture tile:", v, 0, MAXTILES - 1)) sp.picnum = static_cast<short>(v);
        v = sp.lotag; if (promptLong("Sprite properties", "Lo-tag:", v, -32768, 65535)) sp.lotag = static_cast<short>(v);
        v = sp.hitag; if (promptLong("Sprite properties", "Hi-tag:", v, -32768, 65535)) sp.hitag = static_cast<short>(v);
        v = sp.cstat; if (promptLong("Sprite properties", "Cstat:", v, 0, 65535)) sp.cstat = static_cast<short>(v);
        v = sp.pal; if (promptLong("Sprite properties", "Palette:", v, 0, 255)) sp.pal = static_cast<char>(v);
        v = sp.statnum; if (promptLong("Sprite properties", "Status list:", v, 0, MAXSTATUS - 1)) changespritestat(g.sel.wall, static_cast<short>(v));
    }
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty(); updateInspector(); refreshAllViews();
}

/**
 * @brief Handles insert sprite at for this part of the project.
 * @param mx The mx value used by this operation.
 * @param my The my value used by this operation.
 */
static void insertSpriteAt(long mx, long my)
{
    short sect = -1;
    for (short i = 0; i < numsectors; ++i)
    {
        if (inside(mx, my, i) == 1) { sect = i; break; }
    }
    if (sect < 0) return;
    short idx = insertsprite(sect, 0);
    if (idx < 0) return;
    spritetype& sp = sprite[idx];
    sp.x = mx;
    sp.y = my;
    sp.z = getflorzofslope(sect, mx, my);
    sp.cstat = 0;
    sp.picnum = g.selectedTile;
    sp.shade = 0;
    sp.pal = 0;
    sp.clipdist = 32;
    sp.xrepeat = 64;
    sp.yrepeat = 64;
    sp.xoffset = 0;
    sp.yoffset = 0;
    sp.ang = 1536;
    sp.owner = -1;
    sp.xvel = sp.yvel = sp.zvel = 0;
    sp.lotag = sp.hitag = 0;
    sp.extra = -1;
    /**
     * @brief Handles setsprite for this part of the project.
     * @param idx The idx value used by this operation.
     * @param mx The mx value used by this operation.
     * @param my The my value used by this operation.
     * @param z The z value used by this operation.
     * @return The setsprite value.
     */
    setsprite(idx, mx, my, sp.z);
    g.sel.stat = SS_SPRITE;
    g.sel.wall = idx;
    g.sel.sector = sect;
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles sync engine search globals for this part of the project.
     * @param sel The sel value used by this operation.
     * @return The sync engine search globals value.
     */
    syncEngineSearchGlobals(g.sel);
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    /**
     * @brief Handles set status for this part of the project.
     * @param idx The idx value used by this operation.
     * @return The set status value.
     */
    setStatus("Sprite %d inserted.", idx);
}

/**
 * @brief Handles delete selection for this part of the project.
 */
static void deleteSelection()
{
    if (!g.sel.valid()) return;
    if (g.sel.stat == SS_SPRITE)
    {
        /**
         * @brief Handles deletesprite for this part of the project.
         * @param wall The wall value used by this operation.
         * @return The deletesprite value.
         */
        deletesprite(g.sel.wall);
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        g.sel.clear();
        /**
         * @brief Handles sync engine search globals for this part of the project.
         * @param sel The sel value used by this operation.
         * @return The sync engine search globals value.
         */
        syncEngineSearchGlobals(g.sel);
        /**
         * @brief Handles set dirty for this part of the project.
         * @return The set dirty value.
         */
        setDirty(); refreshAllViews();
        return;
    }
    if ((GetKeyState(VK_CONTROL) & 0x8000) && g.sel.sector >= 0)
    {
        /**
         * @brief Handles delete sector for this part of the project.
         * @param sector Index of the map sector for this position.
         * @return The delete sector value.
         */
        deleteSector(g.sel.sector);
        return;
    }
    if (g.sel.wall >= 0)
    {
        /**
         * @brief Handles delete point for this part of the project.
         * @param wall The wall value used by this operation.
         * @return The delete point value.
         */
        deletePoint(g.sel.wall);
    }
}

// -----------------------------------------------------------------------------
// Engine window hosting and 3D rendering.
// -----------------------------------------------------------------------------
/**
 * @brief Handles find engine window for this part of the project.
 * @return The find engine window value.
 */
static HWND findEngineWindow()
{
    HWND hwnd = FindWindowA("BuildGL1DropInWindow", nullptr);
    if (hwnd) return hwnd;
    // Class-name lookup may fail if the title changed; enumerate as a fallback.
    /**
     * @brief Stores or manages the find data data used by this part of the project.
     */
    struct FindData { HWND found = nullptr; } data;
    EnumWindows([](HWND h, LPARAM lp) -> BOOL
        {
            char cls[128] = {};
            /**
             * @brief Returns the current class name a.
             * @param h The h value used by this operation.
             * @param cls The cls value used by this operation.
             * @return The get class name a value.
             */
            GetClassNameA(h, cls, sizeof(cls));
            if (std::strcmp(cls, "BuildGL1DropInWindow") == 0)
            {
                reinterpret_cast<FindData*>(lp)->found = h;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&data));
    return data.found;
}

/**
 * @brief Handles camera forward depth for this part of the project.
 * @param wx The wx value used by this operation.
 * @param wy The wy value used by this operation.
 * @return The camera forward depth value.
 */
static long cameraForwardDepth(long wx, long wy)
{
    const long dx = wx - g.cam.x;
    const long dy = wy - g.cam.y;
    const long fx = sintable[(g.cam.ang + 512) & 2047];
    const long fy = sintable[g.cam.ang & 2047];
    return static_cast<long>((static_cast<std::int64_t>(dx) * fx + static_cast<std::int64_t>(dy) * fy) >> 14);
}

/**
 * @brief Handles project world to3 d screen for this part of the project.
 * @param wx The wx value used by this operation.
 * @param wy The wy value used by this operation.
 * @param wz The wz value used by this operation.
 * @param viewW The view w value used by this operation.
 * @param viewH The view h value used by this operation.
 * @param outX The out x value used by this operation.
 * @param outY The out y value used by this operation.
 * @param outDepth The out depth value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool projectWorldTo3DScreen(long wx, long wy, long wz, int viewW, int viewH, int& outX, int& outY, long& outDepth)
{
    const long dx = wx - g.cam.x;
    const long dy = wy - g.cam.y;
    const long fx = sintable[(g.cam.ang + 512) & 2047];
    const long fy = sintable[g.cam.ang & 2047];
    const long rx = -fy;
    const long ry = fx;

    const long forward = static_cast<long>((static_cast<std::int64_t>(dx) * fx + static_cast<std::int64_t>(dy) * fy) >> 14);
    if (forward <= 64) return false;

    const long side = static_cast<long>((static_cast<std::int64_t>(dx) * rx + static_cast<std::int64_t>(dy) * ry) >> 14);
    const long cx = viewW >> 1;
    outX = static_cast<int>(cx + scale_local(side, cx, forward));

    // pick3D builds a ray with dz = (screenY * 200 / h - horiz) * 2000.
    // This inverse projects a BUILD z coordinate back into that same screen space.
    const double rayDz = (static_cast<double>(wz - g.cam.z) * 16384.0) / static_cast<double>(forward);
    const double screenY = (static_cast<double>(g.cam.horiz) + (rayDz / 2000.0)) * static_cast<double>(viewH) / 200.0;
    outY = static_cast<int>(std::llround(screenY));
    outDepth = forward;
    return true;
}

/**
 * @brief Handles active visible sprite for this part of the project.
 * @param i The i value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool activeVisibleSprite(short i)
{
    if (i < 0 || i >= MAXSPRITES) return false;
    const spritetype& sp = sprite[i];
    if (sp.statnum < 0 || sp.statnum >= MAXSTATUS || sp.sectnum < 0 || sp.sectnum >= MAXSECTORS) return false;
    if (sp.picnum < 0 || sp.picnum >= MAXTILES) return false;
    if (tilesizx[sp.picnum] <= 0 || tilesizy[sp.picnum] <= 0) return false;
    if (sp.cstat & 32768) return false; // Invisible sprite flag.
    return true;
}

/**
 * @brief Handles sprite screen bounds for this part of the project.
 * @param i The i value used by this operation.
 * @param viewW The view w value used by this operation.
 * @param viewH The view h value used by this operation.
 * @param outBox The out box value used by this operation.
 * @param outCenterX The out center x value used by this operation.
 * @param outCenterY The out center y value used by this operation.
 * @param outDepth The out depth value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool spriteScreenBounds(short i, int viewW, int viewH, RECT& outBox, int& outCenterX, int& outCenterY, long& outDepth)
{
    if (!activeVisibleSprite(i)) return false;

    const spritetype& sp = sprite[i];
    const int tileW = max(1, static_cast<int>(tilesizx[sp.picnum]));
    const int tileH = max(1, static_cast<int>(tilesizy[sp.picnum]));
    const int xrep = max(1, static_cast<int>(static_cast<unsigned char>(sp.xrepeat)));
    const int yrep = max(1, static_cast<int>(static_cast<unsigned char>(sp.yrepeat)));

    // BUILD face sprites usually store z at the bottom unless cstat bit 128 centers them.
    // This only needs an editor pick rectangle, so use a deliberately forgiving box.
    const long zHeight = static_cast<long>(tileH) * static_cast<long>(yrep) * 4L;
    const bool centered = (sp.cstat & 128) != 0;
    const long topZ = centered ? sp.z - (zHeight >> 1) : sp.z - zHeight;
    const long bottomZ = centered ? sp.z + (zHeight >> 1) : sp.z;
    const long midZ = topZ + ((bottomZ - topZ) >> 1);

    if (!projectWorldTo3DScreen(sp.x, sp.y, midZ, viewW, viewH, outCenterX, outCenterY, outDepth))
        return false;

    int topX = outCenterX, topY = outCenterY;
    int botX = outCenterX, botY = outCenterY;
    long dummyDepth = outDepth;
    /**
     * @brief Handles project world to3 d screen for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param topZ The top z value used by this operation.
     * @param viewW The view w value used by this operation.
     * @param viewH The view h value used by this operation.
     * @param topX The top x value used by this operation.
     * @param topY The top y value used by this operation.
     * @param dummyDepth The dummy depth value used by this operation.
     * @return The project world to3 d screen value.
     */
    projectWorldTo3DScreen(sp.x, sp.y, topZ, viewW, viewH, topX, topY, dummyDepth);
    /**
     * @brief Handles project world to3 d screen for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param bottomZ The bottom z value used by this operation.
     * @param viewW The view w value used by this operation.
     * @param viewH The view h value used by this operation.
     * @param botX The bot x value used by this operation.
     * @param botY The bot y value used by this operation.
     * @param dummyDepth The dummy depth value used by this operation.
     * @return The project world to3 d screen value.
     */
    projectWorldTo3DScreen(sp.x, sp.y, bottomZ, viewW, viewH, botX, botY, dummyDepth);

    int y0 = min(topY, botY);
    int y1 = max(topY, botY);

    const int scaledW = static_cast<int>((static_cast<double>(tileW) * static_cast<double>(xrep) * static_cast<double>(viewW)) /
        (max(1.0, static_cast<double>(outDepth)) * 8.0));
    const int fallbackH = static_cast<int>((static_cast<double>(tileH) * static_cast<double>(yrep) * static_cast<double>(viewH)) /
        (max(1.0, static_cast<double>(outDepth)) * 8.0));

    const int halfW = clamp_int(scaledW >> 1, 8, 160);
    const int halfH = clamp_int(fallbackH >> 1, 8, 180);
    if (std::abs(y1 - y0) < halfH * 2)
    {
        y0 = outCenterY - halfH;
        y1 = outCenterY + halfH;
    }

    // Wall/floor aligned sprites can have very flat projected height from this approximation.
    // Keep a small click target around their projected center so they remain selectable.
    const int pad = 6;
    outBox.left = outCenterX - halfW - pad;
    outBox.right = outCenterX + halfW + pad;
    outBox.top = y0 - pad;
    outBox.bottom = y1 + pad;

    const int offscreenPad = 256;
    if (outBox.right < -offscreenPad || outBox.left > viewW + offscreenPad ||
        outBox.bottom < -offscreenPad || outBox.top > viewH + offscreenPad)
        return false;

    return true;
}

/**
 * @brief Handles distance to rect2 for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param r The r value used by this operation.
 * @return The distance to rect2 value.
 */
static double distanceToRect2(int x, int y, const RECT& r)
{
    const int cx = clamp_int(x, r.left, r.right);
    const int cy = clamp_int(y, r.top, r.bottom);
    return dist2(x, y, cx, cy);
}

/**
 * @brief Handles pick3 d sprite by screen for this part of the project.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @param viewW The view w value used by this operation.
 * @param viewH The view h value used by this operation.
 * @param maxDepth The max depth value used by this operation.
 * @return The pick3 d sprite by screen value.
 */
static short pick3DSpriteByScreen(int sx, int sy, int viewW, int viewH, long maxDepth)
{
    short bestSprite = -1;
    long bestDepth = 0x7fffffffL;
    double bestCenterDistance = 1.0e30;

    for (short i = 0; i < MAXSPRITES; ++i)
    {
        RECT box{};
        int cx = 0, cy = 0;
        long depth = 0;
        if (!spriteScreenBounds(i, viewW, viewH, box, cx, cy, depth)) continue;

        // If the normal hitscan struck a wall/floor first, do not select sprites
        // that are clearly behind that hit point. A little tolerance helps with
        // large sprites whose visual center can be behind the click surface.
        if (maxDepth > 0 && depth > maxDepth + 1024) continue;

        const double edgeD2 = distanceToRect2(sx, sy, box);
        const double centerD2 = dist2(sx, sy, cx, cy);
        if (edgeD2 > 16.0 * 16.0 && centerD2 > 24.0 * 24.0) continue;

        // Prefer the nearest visible sprite; for equal depths, use the one the
        // user clicked closest to. This behaves better when sprites overlap.
        if (depth < bestDepth || (depth == bestDepth && centerD2 < bestCenterDistance))
        {
            bestDepth = depth;
            bestCenterDistance = centerD2;
            bestSprite = i;
        }
    }

    return bestSprite;
}

/**
 * @brief Handles pick3 d for this part of the project.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @return The pick3 d value.
 */
static Selection pick3D(int sx, int sy)
{
    Selection s;
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param host3d The host3d value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(g.engine ? g.engine : g.host3d, &rc);
    const int w = max(1, rc.right - rc.left);
    const int h = max(1, rc.bottom - rc.top);

    long dax = 16384;
    long day = divscale14_local(sx - (w >> 1), (w >> 1));
    /**
     * @brief Handles rotatepoint for this part of the project.
     * @param dax The dax value used by this operation.
     * @param day The day value used by this operation.
     * @param ang The ang value used by this operation.
     * @param dax The dax value used by this operation.
     * @param day The day value used by this operation.
     * @return The rotatepoint value.
     */
    rotatepoint(0, 0, dax, day, g.cam.ang, &dax, &day);
    const long dz = (scale_local(sy, 200, h) - g.cam.horiz) * 2000;

    short hs = -1, hw = -1, hsp = -1;
    long hx = 0, hy = 0, hz = 0;

    // Most editor sprites are non-blocking, so a normal game hitscan can miss
    // them and return the wall/floor behind them. Temporarily make every active
    // sprite both blocking and hitscan-blocking, then restore cstat immediately.
    std::vector<std::pair<short, short> > forcedSpriteCstats;
    for (short i = 0; i < MAXSPRITES; ++i)
    {
        if (sprite[i].statnum < 0 || sprite[i].statnum >= MAXSTATUS ||
            sprite[i].sectnum < 0 || sprite[i].sectnum >= MAXSECTORS) continue;
        if ((sprite[i].cstat & 257) != 257)
        {
            /**
             * @brief Handles push_back for this part of the project.
             * @return The push_back value.
             */
            forcedSpriteCstats.push_back(std::make_pair(i, sprite[i].cstat));
            sprite[i].cstat = static_cast<short>(sprite[i].cstat | 257);
        }
    }

    /**
     * @brief Handles hitscan for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param z The z value used by this operation.
     * @param sect The sect value used by this operation.
     * @param dax The dax value used by this operation.
     * @param day The day value used by this operation.
     * @param dz The dz value used by this operation.
     * @param hs The hs value used by this operation.
     * @param hw The hw value used by this operation.
     * @param hsp The hsp value used by this operation.
     * @param hx The hx value used by this operation.
     * @param hy The hy value used by this operation.
     * @param hz The hz value used by this operation.
     * @param CLIPMASK1 The clipmask1 value used by this operation.
     * @return The hitscan value.
     */
    hitscan(g.cam.x, g.cam.y, g.cam.z, g.cam.sect, dax, day, dz, &hs, &hw, &hsp, &hx, &hy, &hz, CLIPMASK1);

    for (size_t i = 0; i < forcedSpriteCstats.size(); ++i)
        sprite[forcedSpriteCstats[i].first].cstat = forcedSpriteCstats[i].second;

    const long hitDepth = (hw >= 0 || hs >= 0 || hsp >= 0) ? cameraForwardDepth(hx, hy) : 0;

    if (hsp >= 0)
    {
        s.stat = SS_SPRITE;
        s.wall = hsp;
        s.sector = sprite[hsp].sectnum;
    }
    else
    {
        // Fallback editor hit-test: project all visible sprites into screen space
        // and test the mouse against those rectangles. This makes decorative and
        // non-blocking Duke sprites selectable in 3D mode.
        const short screenSprite = pick3DSpriteByScreen(sx, sy, w, h, hitDepth);
        if (screenSprite >= 0)
        {
            s.stat = SS_SPRITE;
            s.wall = screenSprite;
            s.sector = sprite[screenSprite].sectnum;
        }
    }

    if (s.valid()) return s;

    if (hw >= 0)
    {
        s.stat = (wall[hw].cstat & 16) ? SS_MASKED_WALL : SS_WALL;
        s.wall = hw;
        s.sector = ownerSectorOfWall(hw);
    }
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (hs >= 0)
    {
        long cz = getceilzofslope(hs, hx, hy);
        long fz = getflorzofslope(hs, hx, hy);
        s.stat = (std::labs(hz - cz) < std::labs(hz - fz)) ? SS_CEILING : SS_FLOOR;
        s.sector = hs;
        s.wall = sector[hs].wallptr;
    }

    return s;
}

/**
 * @brief Handles engine child subclass proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The engine child subclass proc value.
 */
static LRESULT CALLBACK EngineChildSubclassProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_LBUTTONDOWN:
    {
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set focus value.
         */
        SetFocus(hwnd);
        POINT p{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        g.sel = pick3D(p.x, p.y);
        /**
         * @brief Handles sync engine search globals for this part of the project.
         * @param sel The sel value used by this operation.
         * @return The sync engine search globals value.
         */
        syncEngineSearchGlobals(g.sel);
        if ((GetKeyState(VK_CONTROL) & 0x8000) && g.sel.valid()) applySelectedTexture();
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if (g.sel.valid())
        {
            g.selectedTile = getSelectedPic();
            /**
             * @brief Handles center texture bar on selected for this part of the project.
             * @return The center texture bar on selected value.
             */
            centerTextureBarOnSelected();
            /**
             * @brief Handles set status for this part of the project.
             * @param stat The stat value used by this operation.
             * @param sector Index of the map sector for this position.
             * @param wall The wall value used by this operation.
             * @return The set status value.
             */
            setStatus("3D selection: stat %d sector %d wall/sprite %d", g.sel.stat, g.sel.sector, g.sel.wall);
        }
        /**
         * @brief Handles refresh all views for this part of the project.
         * @return The refresh all views value.
         */
        refreshAllViews();
        return 0;
    }
    case WM_RBUTTONDOWN:
        g.orbit3D = true;
        g.lastMouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        /**
         * @brief Sets the capture to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set capture value.
         */
        SetCapture(hwnd);
        return 0;
    case WM_RBUTTONUP:
        g.orbit3D = false;
        /**
         * @brief Handles release capture for this part of the project.
         * @return The release capture value.
         */
        ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
        if (g.orbit3D)
        {
            POINT p{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
            const int dx = p.x - g.lastMouse.x;
            const int dy = p.y - g.lastMouse.y;
            g.cam.ang = static_cast<short>((g.cam.ang + dx * 4) & 2047);
            g.cam.horiz = clamp_long(g.cam.horiz + dy, -100, 300);
            g.lastMouse = p;
            return 0;
        }
        break;
    case WM_MOUSEWHEEL:
        g.cam.z -= (GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA) * (4 << 8);
        return 0;
    }
    return CallWindowProcA(g.oldEngineProc, hwnd, msg, wp, lp);
}

/**
 * @brief Handles attach engine window for this part of the project.
 */
static void attachEngineWindow()
{
    if (!g.host3d) return;

    if (!g.engineCreated)
    {
        RECT rc{};
        /**
         * @brief Returns the current client rect.
         * @param host3d The host3d value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        GetClientRect(g.host3d, &rc);
        const int w = max(320, rc.right - rc.left);
        const int h = max(200, rc.bottom - rc.top);
        /**
         * @brief Handles setgamemode for this part of the project.
         * @param w The w value used by this operation.
         * @param h The h value used by this operation.
         * @return The setgamemode value.
         */
        setgamemode(1, w, h);
        g.engine = findEngineWindow();
        g.engineCreated = true;
    }

    if (!g.engine) g.engine = findEngineWindow();
    if (!g.engine) return;

    /**
     * @brief Sets the parent to the value supplied by the caller.
     * @param engine Engine instance used by this example.
     * @param host3d The host3d value used by this operation.
     * @return The set parent value.
     */
    SetParent(g.engine, g.host3d);
    LONG_PTR style = GetWindowLongPtrA(g.engine, GWL_STYLE);
    style &= ~(WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    style |= WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN;
    /**
     * @brief Sets the window long ptr a to the value supplied by the caller.
     * @param engine Engine instance used by this example.
     * @param GWL_STYLE The gwl_style value used by this operation.
     * @param style The style value used by this operation.
     * @return The set window long ptr a value.
     */
    SetWindowLongPtrA(g.engine, GWL_STYLE, style);

    if (!g.oldEngineProc)
        g.oldEngineProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrA(g.engine, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(EngineChildSubclassProc)));

    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param host3d The host3d value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(g.host3d, &rc);
    /**
     * @brief Sets the window pos to the value supplied by the caller.
     * @param engine Engine instance used by this example.
     * @param nullptr The nullptr value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param SWP_FRAMECHANGED The swp_framechanged value used by this operation.
     * @return The set window pos value.
     */
    SetWindowPos(g.engine, nullptr, 0, 0, rc.right - rc.left, rc.bottom - rc.top, SWP_NOZORDER | SWP_SHOWWINDOW | SWP_FRAMECHANGED);
}

/**
 * @brief Handles has3 d input focus for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool has3DInputFocus()
{
    if (!g.main) return false;

    HWND fg = GetForegroundWindow();
    if (!fg) return false;
    HWND root = GetAncestor(fg, GA_ROOT);
    if (fg != g.main && root != g.main) return false;

    HWND focus = GetFocus();
    if (!focus) return true;
    if (focus == g.main || focus == g.host3d || focus == g.engine) return true;
    return g.host3d && IsChild(g.host3d, focus);
}

/**
 * @brief Handles update3 d camera for this part of the project.
 * @param dt The dt value used by this operation.
 */
static void update3DCamera(double dt)
{
    if (g.cam.sect < 0) updatesector(g.cam.x, g.cam.y, &g.cam.sect);
    if (!has3DInputFocus()) return;

    const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
    const long move = static_cast<long>((shift ? 12000.0 : 6000.0) * dt);
    const long turn = static_cast<long>(700.0 * dt);
    long dx = 0, dy = 0;

    if (GetAsyncKeyState(VK_LEFT) & 0x8000) g.cam.ang = static_cast<short>((g.cam.ang - turn) & 2047);
    if (GetAsyncKeyState(VK_RIGHT) & 0x8000) g.cam.ang = static_cast<short>((g.cam.ang + turn) & 2047);
    if (GetAsyncKeyState(VK_UP) & 0x8000) g.cam.horiz = clamp_long(g.cam.horiz - static_cast<long>(200.0 * dt), -100, 300);
    if (GetAsyncKeyState(VK_DOWN) & 0x8000) g.cam.horiz = clamp_long(g.cam.horiz + static_cast<long>(200.0 * dt), -100, 300);

    auto addMove = [&](int angOffset, long amount)
        {
            dx += i64mulscale(sintable[(g.cam.ang + angOffset + 512) & 2047], amount, 14);
            dy += i64mulscale(sintable[(g.cam.ang + angOffset) & 2047], amount, 14);
        };

    if (GetAsyncKeyState('W') & 0x8000) addMove(0, move);
    if (GetAsyncKeyState('S') & 0x8000) addMove(1024, move);
    if (GetAsyncKeyState('A') & 0x8000) addMove(1536, move);
    if (GetAsyncKeyState('D') & 0x8000) addMove(512, move);

    if (dx || dy)
    {
        g.cam.x += dx;
        g.cam.y += dy;
        /**
         * @brief Handles updatesector for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param sect The sect value used by this operation.
         * @return The updatesector value.
         */
        updatesector(g.cam.x, g.cam.y, &g.cam.sect);
    }
    // Vertical flight should feel closer to classic BUILD editor movement.
    // Space/C and PgUp/PgDn now climb/drop much faster than the first pass.
    const long fly = static_cast<long>((shift ? 65536.0 : 32768.0) * dt);
    if (GetAsyncKeyState(VK_SPACE) & 0x8000) g.cam.z -= fly;
    if (GetAsyncKeyState('C') & 0x8000) g.cam.z += fly;
    if (GetAsyncKeyState(VK_PRIOR) & 0x8000) g.cam.z -= fly;
    if (GetAsyncKeyState(VK_NEXT) & 0x8000) g.cam.z += fly;
}

/**
 * @brief Handles render3 d for this part of the project.
 */
static void render3D()
{
    if (g.activeTab != 1) return;
    /**
     * @brief Handles attach engine window for this part of the project.
     * @return The attach engine window value.
     */
    attachEngineWindow();
    if (!g.engine) return;

    LARGE_INTEGER now{};
    /**
     * @brief Handles query performance counter for this part of the project.
     * @param now The now value used by this operation.
     * @return The query performance counter value.
     */
    QueryPerformanceCounter(&now);
    double dt = 1.0 / 60.0;
    if (g.lastTick.QuadPart != 0 && g.freq.QuadPart != 0)
        dt = static_cast<double>(now.QuadPart - g.lastTick.QuadPart) / static_cast<double>(g.freq.QuadPart);
    g.lastTick = now;
    dt = max(0.0, min(dt, 0.1));

    /**
     * @brief Handles update3 d camera for this part of the project.
     * @param dt The dt value used by this operation.
     * @return The update3 d camera value.
     */
    update3DCamera(dt);
    totalclock += static_cast<long>(dt * 120.0);
    /**
     * @brief Handles drawrooms for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param z The z value used by this operation.
     * @param ang The ang value used by this operation.
     * @param horiz The horiz value used by this operation.
     * @param sect The sect value used by this operation.
     * @return The drawrooms value.
     */
    drawrooms(g.cam.x, g.cam.y, g.cam.z, g.cam.ang, g.cam.horiz, g.cam.sect);
    /**
     * @brief Handles drawmasks for this part of the project.
     * @return The drawmasks value.
     */
    drawmasks();
    /**
     * @brief Handles nextpage for this part of the project.
     * @return The nextpage value.
     */
    nextpage();
}

// Called by Build.cpp's private GL window proc.
/**
 * @brief Handles engine_keyboard wnd proc for this part of the project.
 * @param hWnd The h wnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wParam The w param value used by this operation.
 * @param lParam The l param value used by this operation.
 * @return The engine_keyboard wnd proc value.
 */
LRESULT CALLBACK Engine_KeyboardWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    (void)hWnd; (void)lParam;
    switch (msg)
    {
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        if (wParam < 256) g.keys[wParam] = true;
        return 0;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        if (wParam < 256) g.keys[wParam] = false;
        return 0;
    case WM_KILLFOCUS:
    case WM_ACTIVATEAPP:
        if (msg == WM_KILLFOCUS || wParam == FALSE) std::memset(g.keys, 0, sizeof(g.keys));
        return 0;
    default:
        return 0;
    }
}

// -----------------------------------------------------------------------------
// 2D view painting and messages.
//
// The 2D editor no longer renders its map primitives through GDI.  Everything
// in this view is rasterized into a persistent 32-bit BGRA software framebuffer,
// then WM_PAINT copies that buffer to the window with SetDIBitsToDevice.  This
// avoids per-line HPEN/HBRUSH churn, avoids erase/redraw flicker, and keeps GDI
// away from the OpenGL child window used by the 3D backend.
// -----------------------------------------------------------------------------
/**
 * @brief Stores or manages the soft2 d back buffer data used by this part of the project.
 */
struct Soft2DBackBuffer
{
    int w = 0;
    int h = 0;
    std::vector<std::uint32_t> pixels;
    BITMAPINFO bmi{};

    void resize(int nw, int nh)
    {
        nw = max(1, nw);
        nh = max(1, nh);
        if (w == nw && h == nh && !pixels.empty()) return;

        w = nw;
        h = nh;
        pixels.assign(static_cast<size_t>(w) * h, 0xff000000u);

        std::memset(&bmi, 0, sizeof(bmi));
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down DIB
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
    }
};

static Soft2DBackBuffer g_2dBuffer;

/**
 * @brief Handles make color for this part of the project.
 * @param r The r value used by this operation.
 * @param g_ The g_ value used by this operation.
 * @param b The b value used by this operation.
 * @return The make color value.
 */
static std::uint32_t makeColor(std::uint8_t r, std::uint8_t g_, std::uint8_t b)
{
    return 0xff000000u | (static_cast<std::uint32_t>(r) << 16) |
        (static_cast<std::uint32_t>(g_) << 8) | static_cast<std::uint32_t>(b);
}

/**
 * @brief Handles pal color32 for this part of the project.
 * @param idx The idx value used by this operation.
 * @return The pal color32 value.
 */
static std::uint32_t palColor32(int idx)
{
    idx &= 255;
    return makeColor(static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 0]) << 2),
        static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 1]) << 2),
        static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 2]) << 2));
}

/**
 * @brief Handles clear2 d for this part of the project.
 * @param color The color value used by this operation.
 */
static void clear2D(std::uint32_t color)
{
    std::fill(g_2dBuffer.pixels.begin(), g_2dBuffer.pixels.end(), color);
}

/**
 * @brief Handles put pixel2 d for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param color The color value used by this operation.
 */
static void putPixel2D(int x, int y, std::uint32_t color)
{
    if (static_cast<unsigned>(x) >= static_cast<unsigned>(g_2dBuffer.w) ||
        static_cast<unsigned>(y) >= static_cast<unsigned>(g_2dBuffer.h))
        return;
    g_2dBuffer.pixels[static_cast<size_t>(y) * g_2dBuffer.w + x] = color;
}

/**
 * @brief Handles fill rect2 d for this part of the project.
 * @param x0 The x0 value used by this operation.
 * @param y0 The y0 value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param color The color value used by this operation.
 */
static void fillRect2D(int x0, int y0, int x1, int y1, std::uint32_t color)
{
    if (x0 > x1) std::swap(x0, x1);
    if (y0 > y1) std::swap(y0, y1);

    x0 = clamp_int(x0, 0, g_2dBuffer.w);
    x1 = clamp_int(x1, 0, g_2dBuffer.w);
    y0 = clamp_int(y0, 0, g_2dBuffer.h);
    y1 = clamp_int(y1, 0, g_2dBuffer.h);
    if (x0 >= x1 || y0 >= y1) return;

    for (int y = y0; y < y1; ++y)
    {
        std::uint32_t* dst = &g_2dBuffer.pixels[static_cast<size_t>(y) * g_2dBuffer.w + x0];
        std::fill(dst, dst + (x1 - x0), color);
    }
}

/**
 * @brief Handles draw line thin2 d for this part of the project.
 * @param x0 The x0 value used by this operation.
 * @param y0 The y0 value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param color The color value used by this operation.
 */
static void drawLineThin2D(int x0, int y0, int x1, int y1, std::uint32_t color)
{
    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    for (;;)
    {
        /**
         * @brief Handles put pixel2 d for this part of the project.
         * @param x0 The x0 value used by this operation.
         * @param y0 The y0 value used by this operation.
         * @param color The color value used by this operation.
         * @return The put pixel2 d value.
         */
        putPixel2D(x0, y0, color);
        if (x0 == x1 && y0 == y1) break;
        const int e2 = err << 1;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

/**
 * @brief Handles draw line2 d for this part of the project.
 * @param x0 The x0 value used by this operation.
 * @param y0 The y0 value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param color The color value used by this operation.
 * @param width Width in pixels.
 */
static void drawLine2D(int x0, int y0, int x1, int y1, std::uint32_t color, int width = 1)
{
    width = max(1, width);
    if (width <= 1)
    {
        /**
         * @brief Handles draw line thin2 d for this part of the project.
         * @param x0 The x0 value used by this operation.
         * @param y0 The y0 value used by this operation.
         * @param x1 The x1 value used by this operation.
         * @param y1 The y1 value used by this operation.
         * @param color The color value used by this operation.
         * @return The draw line thin2 d value.
         */
        drawLineThin2D(x0, y0, x1, y1, color);
        return;
    }

    const int r = width / 2;
    const int dx = std::abs(x1 - x0);
    const int dy = std::abs(y1 - y0);

    if (dx >= dy)
    {
        for (int o = -r; o <= r; ++o)
            /**
             * @brief Handles draw line thin2 d for this part of the project.
             * @param x0 The x0 value used by this operation.
             * @param o The o value used by this operation.
             * @param x1 The x1 value used by this operation.
             * @param o The o value used by this operation.
             * @param color The color value used by this operation.
             * @return The draw line thin2 d value.
             */
            drawLineThin2D(x0, y0 + o, x1, y1 + o, color);
    }
    else
    {
        for (int o = -r; o <= r; ++o)
            /**
             * @brief Handles draw line thin2 d for this part of the project.
             * @param o The o value used by this operation.
             * @param y0 The y0 value used by this operation.
             * @param o The o value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @param color The color value used by this operation.
             * @return The draw line thin2 d value.
             */
            drawLineThin2D(x0 + o, y0, x1 + o, y1, color);
    }
}

/**
 * @brief Handles draw rect outline2 d for this part of the project.
 * @param x0 The x0 value used by this operation.
 * @param y0 The y0 value used by this operation.
 * @param x1 The x1 value used by this operation.
 * @param y1 The y1 value used by this operation.
 * @param color The color value used by this operation.
 */
static void drawRectOutline2D(int x0, int y0, int x1, int y1, std::uint32_t color)
{
    /**
     * @brief Handles draw line2 d for this part of the project.
     * @param x0 The x0 value used by this operation.
     * @param y0 The y0 value used by this operation.
     * @param x1 The x1 value used by this operation.
     * @param y0 The y0 value used by this operation.
     * @param color The color value used by this operation.
     * @return The draw line2 d value.
     */
    drawLine2D(x0, y0, x1, y0, color);
    /**
     * @brief Handles draw line2 d for this part of the project.
     * @param x1 The x1 value used by this operation.
     * @param y0 The y0 value used by this operation.
     * @param x1 The x1 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param color The color value used by this operation.
     * @return The draw line2 d value.
     */
    drawLine2D(x1, y0, x1, y1, color);
    /**
     * @brief Handles draw line2 d for this part of the project.
     * @param x1 The x1 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param x0 The x0 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param color The color value used by this operation.
     * @return The draw line2 d value.
     */
    drawLine2D(x1, y1, x0, y1, color);
    /**
     * @brief Handles draw line2 d for this part of the project.
     * @param x0 The x0 value used by this operation.
     * @param y1 The y1 value used by this operation.
     * @param x0 The x0 value used by this operation.
     * @param y0 The y0 value used by this operation.
     * @param color The color value used by this operation.
     * @return The draw line2 d value.
     */
    drawLine2D(x0, y1, x0, y0, color);
}

// Minimal editor HUD font. Lowercase input is promoted to uppercase.
/**
 * @brief Handles font5x7 rows for this part of the project.
 * @param ch The ch value used by this operation.
 * @return Pointer to the requested object, or nullptr when unavailable.
 */
static const std::uint8_t* font5x7Rows(char ch)
{
    static const std::uint8_t blank[7] = { 0,0,0,0,0,0,0 };
    static const std::uint8_t qmark[7] = { 0x0e,0x11,0x01,0x02,0x04,0x00,0x04 };

    switch (ch)
    {
    case '0': { static const std::uint8_t r[7] = { 0x0e,0x11,0x13,0x15,0x19,0x11,0x0e }; return r; }
    case '1': { static const std::uint8_t r[7] = { 0x04,0x0c,0x04,0x04,0x04,0x04,0x0e }; return r; }
    case '2': { static const std::uint8_t r[7] = { 0x0e,0x11,0x01,0x02,0x04,0x08,0x1f }; return r; }
    case '3': { static const std::uint8_t r[7] = { 0x1e,0x01,0x01,0x0e,0x01,0x01,0x1e }; return r; }
    case '4': { static const std::uint8_t r[7] = { 0x02,0x06,0x0a,0x12,0x1f,0x02,0x02 }; return r; }
    case '5': { static const std::uint8_t r[7] = { 0x1f,0x10,0x10,0x1e,0x01,0x01,0x1e }; return r; }
    case '6': { static const std::uint8_t r[7] = { 0x06,0x08,0x10,0x1e,0x11,0x11,0x0e }; return r; }
    case '7': { static const std::uint8_t r[7] = { 0x1f,0x01,0x02,0x04,0x08,0x08,0x08 }; return r; }
    case '8': { static const std::uint8_t r[7] = { 0x0e,0x11,0x11,0x0e,0x11,0x11,0x0e }; return r; }
    case '9': { static const std::uint8_t r[7] = { 0x0e,0x11,0x11,0x0f,0x01,0x02,0x0c }; return r; }

    case 'A': { static const std::uint8_t r[7] = { 0x0e,0x11,0x11,0x1f,0x11,0x11,0x11 }; return r; }
    case 'B': { static const std::uint8_t r[7] = { 0x1e,0x11,0x11,0x1e,0x11,0x11,0x1e }; return r; }
    case 'C': { static const std::uint8_t r[7] = { 0x0e,0x11,0x10,0x10,0x10,0x11,0x0e }; return r; }
    case 'D': { static const std::uint8_t r[7] = { 0x1e,0x11,0x11,0x11,0x11,0x11,0x1e }; return r; }
    case 'E': { static const std::uint8_t r[7] = { 0x1f,0x10,0x10,0x1e,0x10,0x10,0x1f }; return r; }
    case 'F': { static const std::uint8_t r[7] = { 0x1f,0x10,0x10,0x1e,0x10,0x10,0x10 }; return r; }
    case 'G': { static const std::uint8_t r[7] = { 0x0e,0x11,0x10,0x17,0x11,0x11,0x0e }; return r; }
    case 'H': { static const std::uint8_t r[7] = { 0x11,0x11,0x11,0x1f,0x11,0x11,0x11 }; return r; }
    case 'I': { static const std::uint8_t r[7] = { 0x0e,0x04,0x04,0x04,0x04,0x04,0x0e }; return r; }
    case 'J': { static const std::uint8_t r[7] = { 0x07,0x02,0x02,0x02,0x12,0x12,0x0c }; return r; }
    case 'K': { static const std::uint8_t r[7] = { 0x11,0x12,0x14,0x18,0x14,0x12,0x11 }; return r; }
    case 'L': { static const std::uint8_t r[7] = { 0x10,0x10,0x10,0x10,0x10,0x10,0x1f }; return r; }
    case 'M': { static const std::uint8_t r[7] = { 0x11,0x1b,0x15,0x15,0x11,0x11,0x11 }; return r; }
    case 'N': { static const std::uint8_t r[7] = { 0x11,0x19,0x15,0x13,0x11,0x11,0x11 }; return r; }
    case 'O': { static const std::uint8_t r[7] = { 0x0e,0x11,0x11,0x11,0x11,0x11,0x0e }; return r; }
    case 'P': { static const std::uint8_t r[7] = { 0x1e,0x11,0x11,0x1e,0x10,0x10,0x10 }; return r; }
    case 'Q': { static const std::uint8_t r[7] = { 0x0e,0x11,0x11,0x11,0x15,0x12,0x0d }; return r; }
    case 'R': { static const std::uint8_t r[7] = { 0x1e,0x11,0x11,0x1e,0x14,0x12,0x11 }; return r; }
    case 'S': { static const std::uint8_t r[7] = { 0x0f,0x10,0x10,0x0e,0x01,0x01,0x1e }; return r; }
    case 'T': { static const std::uint8_t r[7] = { 0x1f,0x04,0x04,0x04,0x04,0x04,0x04 }; return r; }
    case 'U': { static const std::uint8_t r[7] = { 0x11,0x11,0x11,0x11,0x11,0x11,0x0e }; return r; }
    case 'V': { static const std::uint8_t r[7] = { 0x11,0x11,0x11,0x11,0x11,0x0a,0x04 }; return r; }
    case 'W': { static const std::uint8_t r[7] = { 0x11,0x11,0x11,0x15,0x15,0x15,0x0a }; return r; }
    case 'X': { static const std::uint8_t r[7] = { 0x11,0x11,0x0a,0x04,0x0a,0x11,0x11 }; return r; }
    case 'Y': { static const std::uint8_t r[7] = { 0x11,0x11,0x0a,0x04,0x04,0x04,0x04 }; return r; }
    case 'Z': { static const std::uint8_t r[7] = { 0x1f,0x01,0x02,0x04,0x08,0x10,0x1f }; return r; }

    case ' ': return blank;
    case '-': { static const std::uint8_t r[7] = { 0x00,0x00,0x00,0x1f,0x00,0x00,0x00 }; return r; }
    case '+': { static const std::uint8_t r[7] = { 0x00,0x04,0x04,0x1f,0x04,0x04,0x00 }; return r; }
    case '.': { static const std::uint8_t r[7] = { 0x00,0x00,0x00,0x00,0x00,0x0c,0x0c }; return r; }
    case ',': { static const std::uint8_t r[7] = { 0x00,0x00,0x00,0x00,0x0c,0x04,0x08 }; return r; }
    case ':': { static const std::uint8_t r[7] = { 0x00,0x0c,0x0c,0x00,0x0c,0x0c,0x00 }; return r; }
    case '/': { static const std::uint8_t r[7] = { 0x01,0x01,0x02,0x04,0x08,0x10,0x10 }; return r; }
    case '\\': { static const std::uint8_t r[7] = { 0x10,0x10,0x08,0x04,0x02,0x01,0x01 }; return r; }
    case '*': { static const std::uint8_t r[7] = { 0x00,0x15,0x0e,0x1f,0x0e,0x15,0x00 }; return r; }
    case '_': { static const std::uint8_t r[7] = { 0x00,0x00,0x00,0x00,0x00,0x00,0x1f }; return r; }
    case '%': { static const std::uint8_t r[7] = { 0x19,0x1a,0x02,0x04,0x08,0x0b,0x13 }; return r; }
    case '(': { static const std::uint8_t r[7] = { 0x02,0x04,0x08,0x08,0x08,0x04,0x02 }; return r; }
    case ')': { static const std::uint8_t r[7] = { 0x08,0x04,0x02,0x02,0x02,0x04,0x08 }; return r; }
    case '[': { static const std::uint8_t r[7] = { 0x0e,0x08,0x08,0x08,0x08,0x08,0x0e }; return r; }
    case ']': { static const std::uint8_t r[7] = { 0x0e,0x02,0x02,0x02,0x02,0x02,0x0e }; return r; }
    default: return qmark;
    }
}

/**
 * @brief Handles draw char2 d for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param ch The ch value used by this operation.
 * @param color The color value used by this operation.
 * @param scale The scale value used by this operation.
 */
static void drawChar2D(int x, int y, char ch, std::uint32_t color, int scale = 1)
{
    if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
    const std::uint8_t* rows = font5x7Rows(ch);
    scale = max(1, scale);

    for (int ry = 0; ry < 7; ++ry)
    {
        const std::uint8_t bits = rows[ry];
        for (int rx = 0; rx < 5; ++rx)
        {
            if (bits & (1 << (4 - rx)))
                /**
                 * @brief Handles fill rect2 d for this part of the project.
                 * @param scale The scale value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param scale The scale value used by this operation.
                 * @param color The color value used by this operation.
                 * @return The fill rect2 d value.
                 */
                fillRect2D(x + rx * scale, y + ry * scale, x + (rx + 1) * scale, y + (ry + 1) * scale, color);
        }
    }
}

/**
 * @brief Handles draw text2 d for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param text The text value used by this operation.
 * @param color The color value used by this operation.
 * @param scale The scale value used by this operation.
 */
static void drawText2D(int x, int y, const char* text, std::uint32_t color, int scale = 1)
{
    if (!text) return;
    const int step = 6 * max(1, scale);
    int cx = x;
    for (const char* p = text; *p; ++p)
    {
        if (*p == '\n')
        {
            cx = x;
            y += 9 * max(1, scale);
            continue;
        }
        /**
         * @brief Handles draw char2 d for this part of the project.
         * @param cx The cx value used by this operation.
         * @param y The y value used by this operation.
         * @param p The p value used by this operation.
         * @param color The color value used by this operation.
         * @param scale The scale value used by this operation.
         * @return The draw char2 d value.
         */
        drawChar2D(cx, y, *p, color, scale);
        cx += step;
        if (cx >= g_2dBuffer.w - step) break;
    }
}

/**
 * @brief Handles draw2 d grid for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void draw2DGrid(HWND hwnd)
{
    if (g.grid <= 0) return;
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    RECT rc{}; GetClientRect(hwnd, &rc);
    const int gs = gridSize();
    const double z = static_cast<double>(g.zoom) / 16384.0;
    if (z <= 0.00001) return;
    const long left = static_cast<long>(g.viewX - (rc.right * 0.5) / z) - gs * 2;
    const long top = static_cast<long>(g.viewY - (rc.bottom * 0.5) / z) - gs * 2;
    const long right = static_cast<long>(g.viewX + (rc.right * 0.5) / z) + gs * 2;
    const long bottom = static_cast<long>(g.viewY + (rc.bottom * 0.5) / z) + gs * 2;

    const std::uint32_t color = g.gridLock ? makeColor(32, 48, 32) : makeColor(32, 32, 48);
    long firstX = (left / gs) * gs;
    long firstY = (top / gs) * gs;
    for (long x = firstX; x <= right; x += gs)
    {
        int sx1, sy1, sx2, sy2;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param top The top value used by this operation.
         * @param sx1 The sx1 value used by this operation.
         * @param sy1 The sy1 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, x, top, sx1, sy1);
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param bottom The bottom value used by this operation.
         * @param sx2 The sx2 value used by this operation.
         * @param sy2 The sy2 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, x, bottom, sx2, sy2);
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param sx1 The sx1 value used by this operation.
         * @param sy1 The sy1 value used by this operation.
         * @param sx2 The sx2 value used by this operation.
         * @param sy2 The sy2 value used by this operation.
         * @param color The color value used by this operation.
         * @return The draw line2 d value.
         */
        drawLine2D(sx1, sy1, sx2, sy2, color);
    }
    for (long y = firstY; y <= bottom; y += gs)
    {
        int sx1, sy1, sx2, sy2;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param left The left value used by this operation.
         * @param y The y value used by this operation.
         * @param sx1 The sx1 value used by this operation.
         * @param sy1 The sy1 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, left, y, sx1, sy1);
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param right The right value used by this operation.
         * @param y The y value used by this operation.
         * @param sx2 The sx2 value used by this operation.
         * @param sy2 The sy2 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, right, y, sx2, sy2);
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param sx1 The sx1 value used by this operation.
         * @param sy1 The sy1 value used by this operation.
         * @param sx2 The sx2 value used by this operation.
         * @param sy2 The sy2 value used by this operation.
         * @param color The color value used by this operation.
         * @return The draw line2 d value.
         */
        drawLine2D(sx1, sy1, sx2, sy2, color);
    }
}

/**
 * @brief Handles rasterize2 d view for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void rasterize2DView(HWND hwnd)
{
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    RECT rc{}; GetClientRect(hwnd, &rc);
    /**
     * @brief Handles resize for this part of the project.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @return The resize value.
     */
    g_2dBuffer.resize(rc.right - rc.left, rc.bottom - rc.top);
    /**
     * @brief Handles clear2 d for this part of the project.
     * @return The clear2 d value.
     */
    clear2D(makeColor(0, 0, 0));

    /**
     * @brief Handles draw2 d grid for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The draw2 d grid value.
     */
    draw2DGrid(hwnd);

    // Draw sectors/walls.
    for (short i = 0; i < numwalls; ++i)
    {
        if (wall[i].point2 < 0 || wall[i].point2 >= numwalls) continue;
        if (wall[i].nextwall >= 0 && i > wall[i].nextwall) continue; // avoid duplicate red walls

        int x1, y1, x2, y2;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param x1 The x1 value used by this operation.
         * @param y1 The y1 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[i].x, wall[i].y, x1, y1);
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param x2 The x2 value used by this operation.
         * @param y2 The y2 value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[wall[i].point2].x, wall[wall[i].point2].y, x2, y2);

        std::uint32_t c = (wall[i].nextsector >= 0) ? makeColor(220, 40, 40) : makeColor(210, 210, 210);
        if (wall[i].cstat & 1) c = makeColor(255, 180, 40);
        const int width = (g.sel.valid() && g.sel.wall == i && (g.sel.stat == SS_WALL || g.sel.stat == SS_MASKED_WALL)) ? 3 : 1;
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param x1 The x1 value used by this operation.
         * @param y1 The y1 value used by this operation.
         * @param x2 The x2 value used by this operation.
         * @param y2 The y2 value used by this operation.
         * @param c The c value used by this operation.
         * @param width Width in pixels.
         * @return The draw line2 d value.
         */
        drawLine2D(x1, y1, x2, y2, c, width);
    }

    // Highlight a selected 2D sector by outlining all of its walls.
    if (selectedSectorValid() && (g.sel.stat == SS_FLOOR || g.sel.stat == SS_CEILING))
    {
        const int start = sector[g.sel.sector].wallptr;
        const int end = start + sector[g.sel.sector].wallnum;
        for (int wi = start; wi < end && wi >= 0 && wi < numwalls; ++wi)
        {
            if (wall[wi].point2 < 0 || wall[wi].point2 >= numwalls) continue;
            int x1, y1, x2, y2;
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, wall[wi].x, wall[wi].y, x1, y1);
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, wall[wall[wi].point2].x, wall[wall[wi].point2].y, x2, y2);
            /**
             * @brief Handles draw line2 d for this part of the project.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @return The draw line2 d value.
             */
            drawLine2D(x1, y1, x2, y2, makeColor(80, 255, 80), 3);
        }
    }

    // Draw vertices.
    for (short i = 0; i < numwalls; ++i)
    {
        int sx, sy;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param sx The sx value used by this operation.
         * @param sy The sy value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, wall[i].x, wall[i].y, sx, sy);
        /**
         * @brief Handles fill rect2 d for this part of the project.
         * @return The fill rect2 d value.
         */
        fillRect2D(sx - 2, sy - 2, sx + 3, sy + 3, makeColor(180, 180, 180));
    }

    // Draw sprites.
    for (short i = 0; i < MAXSPRITES; ++i)
    {
        if (sprite[i].statnum < 0 || sprite[i].statnum >= MAXSTATUS ||
            sprite[i].sectnum < 0 || sprite[i].sectnum >= MAXSECTORS) continue;
        int sx, sy;
        /**
         * @brief Handles map to screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param sx The sx value used by this operation.
         * @param sy The sy value used by this operation.
         * @return The map to screen value.
         */
        mapToScreen(hwnd, sprite[i].x, sprite[i].y, sx, sy);
        const std::uint32_t c = (g.sel.stat == SS_SPRITE && g.sel.wall == i) ? makeColor(80, 255, 80) : makeColor(80, 180, 255);
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param sy The sy value used by this operation.
         * @param sy The sy value used by this operation.
         * @param c The c value used by this operation.
         * @return The draw line2 d value.
         */
        drawLine2D(sx - 5, sy, sx + 5, sy, c, 2);
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param sx The sx value used by this operation.
         * @param sx The sx value used by this operation.
         * @param c The c value used by this operation.
         * @return The draw line2 d value.
         */
        drawLine2D(sx, sy - 5, sx, sy + 5, c, 2);
        const int ax = sx + ((sintable[(sprite[i].ang + 512) & 2047]) >> 12);
        const int ay = sy + ((sintable[sprite[i].ang & 2047]) >> 12);
        /**
         * @brief Handles draw line2 d for this part of the project.
         * @param sx The sx value used by this operation.
         * @param sy The sy value used by this operation.
         * @param ax The ax value used by this operation.
         * @param ay The ay value used by this operation.
         * @param c The c value used by this operation.
         * @return The draw line2 d value.
         */
        drawLine2D(sx, sy, ax, ay, c, 1);
    }

    auto drawArrow = [&](long x, long y, short a, std::uint32_t c)
        {
            int sx, sy;
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param sx The sx value used by this operation.
             * @param sy The sy value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, x, y, sx, sy);
            int dx = sintable[(a + 512) & 2047] >> 10;
            int dy = sintable[a & 2047] >> 10;
            /**
             * @brief Handles draw line2 d for this part of the project.
             * @param sx The sx value used by this operation.
             * @param sy The sy value used by this operation.
             * @param dx The dx value used by this operation.
             * @param dy The dy value used by this operation.
             * @param c The c value used by this operation.
             * @return The draw line2 d value.
             */
            drawLine2D(sx, sy, sx + dx, sy + dy, c, 2);
            /**
             * @brief Handles draw line2 d for this part of the project.
             * @param dx The dx value used by this operation.
             * @param dy The dy value used by this operation.
             * @param c The c value used by this operation.
             * @return The draw line2 d value.
             */
            drawLine2D(sx + dx, sy + dy, sx + dx - dy / 2, sy + dy + dx / 2, c, 1);
            /**
             * @brief Handles draw line2 d for this part of the project.
             * @param dx The dx value used by this operation.
             * @param dy The dy value used by this operation.
             * @param c The c value used by this operation.
             * @return The draw line2 d value.
             */
            drawLine2D(sx + dx, sy + dy, sx + dx + dy / 2, sy + dy - dx / 2, c, 1);
        };
    /**
     * @brief Handles draw arrow for this part of the project.
     * @param startx The startx value used by this operation.
     * @param starty The starty value used by this operation.
     * @param startang The startang value used by this operation.
     * @return The draw arrow value.
     */
    drawArrow(g.startx, g.starty, g.startang, makeColor(160, 120, 60));
    /**
     * @brief Handles draw arrow for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param ang The ang value used by this operation.
     * @return The draw arrow value.
     */
    drawArrow(g.cam.x, g.cam.y, g.cam.ang, makeColor(255, 255, 255));

    if (g.showTags)
    {
        for (short s = 0; s < numsectors; ++s)
        {
            long ax = 0, ay = 0;
            const int start = sector[s].wallptr;
            const int end = start + sector[s].wallnum;
            if (start < 0 || end > numwalls || sector[s].wallnum <= 0) continue;
            for (int w = start; w < end; ++w) { ax += wall[w].x; ay += wall[w].y; }
            ax /= sector[s].wallnum;
            ay /= sector[s].wallnum;

            int sx, sy;
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param ax The ax value used by this operation.
             * @param ay The ay value used by this operation.
             * @param sx The sx value used by this operation.
             * @param sy The sy value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, ax, ay, sx, sy);
            char buf[64];
            std::snprintf(buf, sizeof(buf), "S%d L%d H%d", s, sector[s].lotag, sector[s].hitag);
            /**
             * @brief Handles draw text2 d for this part of the project.
             * @param buf The buf value used by this operation.
             * @return The draw text2 d value.
             */
            drawText2D(sx - 20, sy - 8, buf, makeColor(180, 180, 80));
        }
    }

    if (g.drawingSector && !g.drawPts.empty())
    {
        for (size_t i = 0; i < g.drawPts.size(); ++i)
        {
            POINT a = g.drawPts[i];
            POINT b = (i + 1 < g.drawPts.size()) ? g.drawPts[i + 1] : g.lastMapMouse;
            int x1, y1, x2, y2;
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, a.x, a.y, x1, y1);
            /**
             * @brief Handles map to screen for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @return The map to screen value.
             */
            mapToScreen(hwnd, b.x, b.y, x2, y2);
            /**
             * @brief Handles draw line2 d for this part of the project.
             * @param x1 The x1 value used by this operation.
             * @param y1 The y1 value used by this operation.
             * @param x2 The x2 value used by this operation.
             * @param y2 The y2 value used by this operation.
             * @return The draw line2 d value.
             */
            drawLine2D(x1, y1, x2, y2, makeColor(80, 255, 80), 2);
        }
    }

    char status[512];
    std::snprintf(status, sizeof(status), "2D POS %ld,%ld  ZOOM %ld  GRID %d%s  SECTORS %d WALLS %d  %s",
        g.lastMapMouse.x, g.lastMapMouse.y, g.zoom, g.grid,
        /**
         * @brief Handles c_str for this part of the project.
         * @return The c_str value.
         */
        g.gridLock ? " LOCKED" : " FREE", numsectors, numwalls, g.status.c_str());

    // Small dark backing strip so the software-font HUD remains readable.
    /**
     * @brief Handles fill rect2 d for this part of the project.
     * @return The fill rect2 d value.
     */
    fillRect2D(4, 4, min(g_2dBuffer.w - 4, 4 + static_cast<int>(std::strlen(status)) * 6 + 8), 18, makeColor(8, 8, 8));
    /**
     * @brief Handles draw rect outline2 d for this part of the project.
     * @return The draw rect outline2 d value.
     */
    drawRectOutline2D(4, 4, min(g_2dBuffer.w - 4, 4 + static_cast<int>(std::strlen(status)) * 6 + 8), 18, makeColor(32, 32, 32));
    /**
     * @brief Handles draw text2 d for this part of the project.
     * @param status The status value used by this operation.
     * @return The draw text2 d value.
     */
    drawText2D(8, 8, status, makeColor(230, 230, 230));
}

/**
 * @brief Handles draw2 d view for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param paintDC The paint dc value used by this operation.
 */
static void draw2DView(HWND hwnd, HDC paintDC)
{
    /**
     * @brief Handles rasterize2 d view for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The rasterize2 d view value.
     */
    rasterize2DView(hwnd);
    /**
     * @brief Sets the di bits to device to the value supplied by the caller.
     * @param paintDC The paint dc value used by this operation.
     * @param bmi The bmi value used by this operation.
     * @param DIB_RGB_COLORS The dib_rgb_colors value used by this operation.
     * @return The set di bits to device value.
     */
    SetDIBitsToDevice(paintDC,
        0, 0,
        static_cast<DWORD>(g_2dBuffer.w),
        static_cast<DWORD>(g_2dBuffer.h),
        0, 0,
        0,
        static_cast<UINT>(g_2dBuffer.h),
        /**
         * @brief Handles data for this part of the project.
         * @return The data value.
         */
        g_2dBuffer.pixels.data(),
        &g_2dBuffer.bmi,
        DIB_RGB_COLORS);
}

/**
 * @brief Handles begin or add draw point for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void beginOrAddDrawPoint(HWND hwnd)
{
    POINT p = screenToMap(hwnd, g.lastMouse.x, g.lastMouse.y, true);
    if (!g.drawingSector)
    {
        g.drawingSector = true;
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        g.drawPts.clear();
        /**
         * @brief Handles push_back for this part of the project.
         * @param p The p value used by this operation.
         * @return The push_back value.
         */
        g.drawPts.push_back(p);
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Sector drawing started. Add points with Space/click; close with Enter.");
    }
    else
    {
        if (g.drawPts.size() >= 3)
        {
            POINT first = g.drawPts.front();
            const long closeMap = screenPixelsToMap(hwnd, 10);
            if (dist2(first.x, first.y, p.x, p.y) <= static_cast<double>(closeMap) * closeMap)
            {
                /**
                 * @brief Handles commit drawn sector for this part of the project.
                 * @return The commit drawn sector value.
                 */
                commitDrawnSector();
                return;
            }
        }
        if (g.drawPts.empty() || g.drawPts.back().x != p.x || g.drawPts.back().y != p.y)
            /**
             * @brief Handles push_back for this part of the project.
             * @param p The p value used by this operation.
             * @return The push_back value.
             */
            g.drawPts.push_back(p);
    }
    /**
     * @brief Handles invalidate rect for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param FALSE The false value used by this operation.
     * @return The invalidate rect value.
     */
    InvalidateRect(hwnd, nullptr, FALSE);
}

/**
 * @brief Handles insert point at screen for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param sx The sx value used by this operation.
 * @param sy The sy value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool insertPointAtScreen(HWND hwnd, int sx, int sy)
{
    double t = 0.0;
    short line = nearestLineAtScreen(hwnd, sx, sy, &t);
    if (line < 0)
    {
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Right-click Add Point needs the cursor near a wall.");
        return false;
    }

    const walltype& a = wall[line];
    const walltype& b = wall[a.point2];
    long x = static_cast<long>(std::llround(a.x + (b.x - a.x) * t));
    long y = static_cast<long>(std::llround(a.y + (b.y - a.y) * t));
    /**
     * @brief Handles snap point for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The snap point value.
     */
    snapPoint(x, y);
    if (!insertPointOnWall(line, x, y)) return false;
    /**
     * @brief Handles set status for this part of the project.
     * @param line The line value used by this operation.
     * @return The set status value.
     */
    setStatus("Point inserted on wall %d.", line);
    return true;
}

/**
 * @brief Handles insert point at mouse for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void insertPointAtMouse(HWND hwnd)
{
    /**
     * @brief Handles insert point at screen for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The insert point at screen value.
     */
    insertPointAtScreen(hwnd, g.lastMouse.x, g.lastMouse.y);
}

/**
 * @brief Handles sector at map point for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @return The sector at map point value.
 */
static short sectorAtMapPoint(long x, long y)
{
    short sect = g.cam.sect;
    /**
     * @brief Handles updatesector for this part of the project.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param sect The sect value used by this operation.
     * @return The updatesector value.
     */
    updatesector(x, y, &sect);
    if (sect >= 0 && sect < numsectors) return sect;

    for (short i = 0; i < numsectors; ++i)
        if (inside(x, y, i) == 1) return i;

    return -1;
}

/**
 * @brief Handles move camera to map point for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 */
static void moveCameraToMapPoint(long x, long y)
{
    g.cam.x = x;
    g.cam.y = y;
    g.cam.sect = sectorAtMapPoint(x, y);
    g.viewX = x;
    g.viewY = y;
    /**
     * @brief Handles set status for this part of the project.
     * @param ld The ld value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The set status value.
     */
    setStatus("Camera moved to %ld,%ld%s", x, y, g.cam.sect >= 0 ? "." : " (outside sectors).");
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
}

/**
 * @brief Handles place start at map point for this part of the project.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 */
static void placeStartAtMapPoint(long x, long y)
{
    g.startx = x;
    g.starty = y;
    g.startz = g.cam.z;
    g.startang = g.cam.ang;
    g.startsect = sectorAtMapPoint(x, y);
    /**
     * @brief Handles set dirty for this part of the project.
     * @return The set dirty value.
     */
    setDirty();
    /**
     * @brief Handles set status for this part of the project.
     * @param ld The ld value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @return The set status value.
     */
    setStatus("Player start placed at %ld,%ld%s", x, y, g.startsect >= 0 ? "." : " (outside sectors).");
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
}

/**
 * @brief Handles show2 d context menu for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param clientX The client x value used by this operation.
 * @param clientY The client y value used by this operation.
 * @param mapX The map x value used by this operation.
 * @param mapY The map y value used by this operation.
 */
static void show2DContextMenu(HWND hwnd, int clientX, int clientY, long mapX, long mapY)
{
    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_STRING The mf_string value used by this operation.
     * @param ID_CTX_MOVE_CAMERA_HERE The id_ctx_move_camera_here value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_STRING, ids::ID_CTX_MOVE_CAMERA_HERE, "Move camera to here");
    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_STRING The mf_string value used by this operation.
     * @param ID_CTX_PLACE_START_HERE The id_ctx_place_start_here value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_STRING, ids::ID_CTX_PLACE_START_HERE, "Place start position here");
    /**
     * @brief Handles append menu a for this part of the project.
     * @param menu The menu value used by this operation.
     * @param MF_STRING The mf_string value used by this operation.
     * @param ID_CTX_ADD_POINT_HERE The id_ctx_add_point_here value used by this operation.
     * @return The append menu a value.
     */
    AppendMenuA(menu, MF_STRING, ids::ID_CTX_ADD_POINT_HERE, "Add point here");
    if (nearestLineAtScreen(hwnd, clientX, clientY) < 0)
        /**
         * @brief Handles enable menu item for this part of the project.
         * @param menu The menu value used by this operation.
         * @param ID_CTX_ADD_POINT_HERE The id_ctx_add_point_here value used by this operation.
         * @param MF_GRAYED The mf_grayed value used by this operation.
         * @return The enable menu item value.
         */
        EnableMenuItem(menu, ids::ID_CTX_ADD_POINT_HERE, MF_BYCOMMAND | MF_GRAYED);

    POINT screenPt{ clientX, clientY };
    /**
     * @brief Handles client to screen for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param screenPt The screen pt value used by this operation.
     * @return The client to screen value.
     */
    ClientToScreen(hwnd, &screenPt);
    const int cmd = TrackPopupMenu(menu, TPM_RETURNCMD | TPM_RIGHTBUTTON, screenPt.x, screenPt.y, 0, hwnd, nullptr);
    /**
     * @brief Handles destroy menu for this part of the project.
     * @param menu The menu value used by this operation.
     * @return The destroy menu value.
     */
    DestroyMenu(menu);

    if (cmd == ids::ID_CTX_MOVE_CAMERA_HERE)
        /**
         * @brief Handles move camera to map point for this part of the project.
         * @param mapX The map x value used by this operation.
         * @param mapY The map y value used by this operation.
         * @return The move camera to map point value.
         */
        moveCameraToMapPoint(mapX, mapY);
    /**
     * @brief Handles if for this part of the project.
     * @param cmd The cmd value used by this operation.
     * @return The if value.
     */
    else if (cmd == ids::ID_CTX_PLACE_START_HERE)
        /**
         * @brief Handles place start at map point for this part of the project.
         * @param mapX The map x value used by this operation.
         * @param mapY The map y value used by this operation.
         * @return The place start at map point value.
         */
        placeStartAtMapPoint(mapX, mapY);
    /**
     * @brief Handles if for this part of the project.
     * @param cmd The cmd value used by this operation.
     * @return The if value.
     */
    else if (cmd == ids::ID_CTX_ADD_POINT_HERE)
        /**
         * @brief Handles insert point at screen for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param clientX The client x value used by this operation.
         * @param clientY The client y value used by this operation.
         * @return The insert point at screen value.
         */
        insertPointAtScreen(hwnd, clientX, clientY);
}

/**
 * @brief Handles view2 d proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The view2 d proc value.
 */
static LRESULT CALLBACK View2DProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_SETFOCUS:
        return 0;
    case WM_TIMER:
        if (wp == ids::TIMER_2D_REFRESH)
        {
            /**
             * @brief Handles kill timer for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param TIMER_2D_REFRESH The timer_2 d_refresh value used by this operation.
             * @return The kill timer value.
             */
            KillTimer(hwnd, ids::TIMER_2D_REFRESH);
            g.pending2DInvalidate = false;
            g.last2DInvalidateTick = GetTickCount();
            /**
             * @brief Handles invalidate rect for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @param nullptr The nullptr value used by this operation.
             * @param FALSE The false value used by this operation.
             * @return The invalidate rect value.
             */
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw2 d view for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw2 d view value.
         */
        draw2DView(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_MOUSEMOVE:
    {
        POINT p{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        POINT mp = screenToMap(hwnd, p.x, p.y, false);
        g.lastMapMouse = mp;
        if (g.panning2D)
        {
            const int totalDx = p.x - g.rightClickStart.x;
            const int totalDy = p.y - g.rightClickStart.y;
            if (std::abs(totalDx) > 3 || std::abs(totalDy) > 3)
                g.panning2DMoved = true;

            if (g.panning2DMoved)
            {
                const double z = static_cast<double>(g.zoom) / 16384.0;
                if (z > 0.00001)
                {
                    g.viewX -= static_cast<long>((p.x - g.lastMouse.x) / z);
                    g.viewY -= static_cast<long>((p.y - g.lastMouse.y) / z);
                }
                /**
                 * @brief Handles request2 d refresh for this part of the project.
                 * @param hwnd The hwnd value used by this operation.
                 * @return The request2 d refresh value.
                 */
                request2DRefresh(hwnd);
            }
            g.lastMouse = p;
        }
        /**
         * @brief Handles if for this part of the project.
         * @param draggingPoint The dragging point value used by this operation.
         * @return The if value.
         */
        else if (g.draggingPoint)
        {
            POINT sp = screenToMap(hwnd, p.x, p.y, true);
            if (moveJoinedPoint(g.dragPointWall, sp.x, sp.y))
                /**
                 * @brief Handles request2 d refresh for this part of the project.
                 * @param hwnd The hwnd value used by this operation.
                 * @return The request2 d refresh value.
                 */
                request2DRefresh(hwnd);
        }
        /**
         * @brief Handles if for this part of the project.
         * @param draggingSprite The dragging sprite value used by this operation.
         * @return The if value.
         */
        else if (g.draggingSprite)
        {
            POINT sp = screenToMap(hwnd, p.x, p.y, true);
            spritetype& spr = sprite[g.dragSprite];
            if (spr.x != sp.x || spr.y != sp.y)
            {
                spr.x = sp.x;
                spr.y = sp.y;
                /**
                 * @brief Handles setsprite for this part of the project.
                 * @param dragSprite The drag sprite value used by this operation.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @param z The z value used by this operation.
                 * @return The setsprite value.
                 */
                setsprite(g.dragSprite, spr.x, spr.y, spr.z);
                g.sel.sector = spr.sectnum;
                g.dragSpriteMoved = true;
                /**
                 * @brief Handles mark dirty during drag for this part of the project.
                 * @return The mark dirty during drag value.
                 */
                markDirtyDuringDrag();
                /**
                 * @brief Handles request2 d refresh for this part of the project.
                 * @param hwnd The hwnd value used by this operation.
                 * @return The request2 d refresh value.
                 */
                request2DRefresh(hwnd);
            }
        }
        /**
         * @brief Handles if for this part of the project.
         * @param drawingSector The drawing sector value used by this operation.
         * @return The if value.
         */
        else if (g.drawingSector)
        {
            POINT sp = screenToMap(hwnd, p.x, p.y, true);
            if (g.lastMapMouse.x != sp.x || g.lastMapMouse.y != sp.y)
            {
                g.lastMapMouse = sp;
                /**
                 * @brief Handles request2 d refresh for this part of the project.
                 * @param hwnd The hwnd value used by this operation.
                 * @return The request2 d refresh value.
                 */
                request2DRefresh(hwnd);
            }
        }
        else
        {
            /**
             * @brief Handles request2 d refresh for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @return The request2 d refresh value.
             */
            request2DRefresh(hwnd);
        }

        if (!g.panning2D)
            g.lastMouse = p;
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set focus value.
         */
        SetFocus(hwnd);
        /**
         * @brief Sets the capture to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set capture value.
         */
        SetCapture(hwnd);
        g.lastMouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        POINT mp = screenToMap(hwnd, g.lastMouse.x, g.lastMouse.y, false);
        g.lastMapMouse = mp;
        g.dragPointMoved = false;
        g.dragSpriteMoved = false;
        g.dragDirtySet = false;

        if (g.drawingSector)
        {
            /**
             * @brief Handles begin or add draw point for this part of the project.
             * @param hwnd The hwnd value used by this operation.
             * @return The begin or add draw point value.
             */
            beginOrAddDrawPoint(hwnd);
            return 0;
        }

        short spr = nearestSpriteAtScreen(hwnd, g.lastMouse.x, g.lastMouse.y);
        short pt = nearestPointAtScreen(hwnd, g.lastMouse.x, g.lastMouse.y);
        if (spr >= 0)
        {
            // Sprite picking intentionally wins over nearby wall/sector picking.
            // A Shift-click still lets mappers grab a vertex under a sprite.
            if ((GetKeyState(VK_SHIFT) & 0x8000) && pt >= 0)
            {
                g.draggingPoint = true;
                g.dragPointWall = pt;
                g.dragOldX = wall[pt].x;
                g.dragOldY = wall[pt].y;
                g.sel.stat = SS_WALL;
                g.sel.wall = pt;
                g.sel.sector = ownerSectorOfWall(pt);
            }
            else
            {
                g.draggingSprite = true;
                g.dragSprite = spr;
                g.sel.stat = SS_SPRITE;
                g.sel.wall = spr;
                g.sel.sector = sprite[spr].sectnum;
            }
        }
        /**
         * @brief Handles if for this part of the project.
         * @return The if value.
         */
        else if (pt >= 0)
        {
            g.draggingPoint = true;
            g.dragPointWall = pt;
            g.dragOldX = wall[pt].x;
            g.dragOldY = wall[pt].y;
            g.sel.stat = SS_WALL;
            g.sel.wall = pt;
            g.sel.sector = ownerSectorOfWall(pt);
        }
        else
        {
            g.sel = pick2DAtScreen(hwnd, g.lastMouse.x, g.lastMouse.y, mp.x, mp.y);
            if ((GetKeyState(VK_CONTROL) & 0x8000) && g.sel.valid()) applySelectedTexture();
        }
        /**
         * @brief Handles sync engine search globals for this part of the project.
         * @param sel The sel value used by this operation.
         * @return The sync engine search globals value.
         */
        syncEngineSearchGlobals(g.sel);
        if (g.sel.valid())
        {
            g.selectedTile = getSelectedPic();
            /**
             * @brief Handles center texture bar on selected for this part of the project.
             * @return The center texture bar on selected value.
             */
            centerTextureBarOnSelected();
        }
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param FALSE The false value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_LBUTTONUP:
    {
        const bool wasDraggingPoint = g.draggingPoint;
        const bool wasDraggingSprite = g.draggingSprite;
        g.draggingPoint = false;
        g.draggingSprite = false;
        /**
         * @brief Handles release capture for this part of the project.
         * @return The release capture value.
         */
        ReleaseCapture();
        if (wasDraggingPoint) finalizePointDrag();
        if (wasDraggingSprite && g.dragSpriteMoved)
        {
            /**
             * @brief Handles update inspector for this part of the project.
             * @return The update inspector value.
             */
            updateInspector();
            /**
             * @brief Handles set status for this part of the project.
             * @param dragSprite The drag sprite value used by this operation.
             * @return The set status value.
             */
            setStatus("Sprite %d moved.", g.dragSprite);
        }
        g.dragPointMoved = false;
        g.dragSpriteMoved = false;
        g.dragDirtySet = false;
        return 0;
    }
    case WM_CAPTURECHANGED:
        if (g.draggingPoint) finalizePointDrag();
        if (g.draggingSprite && g.dragSpriteMoved) updateInspector();
        g.panning2D = false;
        g.panning2DMoved = false;
        g.draggingPoint = false;
        g.draggingSprite = false;
        g.dragPointMoved = false;
        g.dragSpriteMoved = false;
        g.dragDirtySet = false;
        return 0;
    case WM_RBUTTONDOWN:
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set focus value.
         */
        SetFocus(hwnd);
        g.panning2D = true;
        g.panning2DMoved = false;
        g.lastMouse = { GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        g.rightClickStart = g.lastMouse;
        g.rightClickMap = screenToMap(hwnd, g.lastMouse.x, g.lastMouse.y, false);
        /**
         * @brief Sets the capture to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set capture value.
         */
        SetCapture(hwnd);
        return 0;
    case WM_RBUTTONUP:
    {
        POINT p{ GET_X_LPARAM(lp), GET_Y_LPARAM(lp) };
        POINT mp = screenToMap(hwnd, p.x, p.y, false);
        const bool showMenu = !g.panning2DMoved;
        g.panning2D = false;
        g.panning2DMoved = false;
        /**
         * @brief Handles release capture for this part of the project.
         * @return The release capture value.
         */
        ReleaseCapture();
        if (showMenu) show2DContextMenu(hwnd, p.x, p.y, mp.x, mp.y);
        return 0;
    }
    case WM_MOUSEWHEEL:
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        if (delta > 0) g.zoom = min(g.zoom + (g.zoom >> 3) + 1, 65536);
        else g.zoom = max(g.zoom - (g.zoom >> 3), 24);
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param FALSE The false value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    case WM_KEYDOWN:
        switch (wp)
        {
        /**
         * @brief Handles begin or add draw point for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The begin or add draw point value.
         */
        case VK_SPACE: beginOrAddDrawPoint(hwnd); return 0;
        /**
         * @brief Handles if for this part of the project.
         * @param drawingSector The drawing sector value used by this operation.
         * @return The if value.
         */
        case VK_RETURN: if (g.drawingSector) commitDrawnSector(); else pasteProps(); return 0;
        case VK_ESCAPE: g.drawingSector = false; g.drawPts.clear(); InvalidateRect(hwnd, nullptr, FALSE); return 0;
        /**
         * @brief Handles insert point at mouse for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The insert point at mouse value.
         */
        case VK_INSERT: insertPointAtMouse(hwnd); return 0;
        /**
         * @brief Handles delete selection for this part of the project.
         * @return The delete selection value.
         */
        case VK_DELETE: deleteSelection(); return 0;
        /**
         * @brief Handles insert sprite at for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The insert sprite at value.
         */
        case 'S': insertSpriteAt(g.lastMapMouse.x, g.lastMapMouse.y); return 0;
        case 'G': g.grid = (g.grid + 1) % 7; setStatus("Grid %d", g.grid); InvalidateRect(hwnd, nullptr, FALSE); return 0;
        case 'L': g.gridLock = !g.gridLock; setStatus("Grid lock %s", g.gridLock ? "ON" : "OFF"); InvalidateRect(hwnd, nullptr, FALSE); return 0;
        /**
         * @brief Handles apply selected texture for this part of the project.
         * @return The apply selected texture value.
         */
        case 'V': applySelectedTexture(); return 0;
        /**
         * @brief Handles copy props for this part of the project.
         * @return The copy props value.
         */
        case VK_TAB: copyProps(); return 0;
        /**
         * @brief Handles toggle blocking for this part of the project.
         * @return The toggle blocking value.
         */
        case 'B': toggleBlocking(); return 0;
        /**
         * @brief Handles toggle masked for this part of the project.
         * @return The toggle masked value.
         */
        case 'M': toggleMasked(); return 0;
        /**
         * @brief Handles if for this part of the project.
         * @param x8000 The x8000 value used by this operation.
         * @return The if value.
         */
        case 'T': if (GetKeyState(VK_CONTROL) & 0x8000) { g.showTags = !g.showTags; InvalidateRect(hwnd, nullptr, FALSE); }
                /**
                 * @brief Handles toggle translucent for this part of the project.
                 * @return The toggle translucent value.
                 */
                else toggleTranslucent(); return 0;
        /**
         * @brief Handles toggle parallax for this part of the project.
         * @return The toggle parallax value.
         */
        case 'P': toggleParallax(); return 0;
        /**
         * @brief Handles toggle one way for this part of the project.
         * @return The toggle one way value.
         */
        case '1': toggleOneWay(); return 0;
        /**
         * @brief Handles shade selection for this part of the project.
         * @return The shade selection value.
         */
        case VK_OEM_MINUS: shadeSelection(+1); return 0;
        /**
         * @brief Handles shade selection for this part of the project.
         * @return The shade selection value.
         */
        case VK_OEM_PLUS: shadeSelection(-1); return 0;
        /**
         * @brief Handles z adjust selection for this part of the project.
         * @return The z adjust selection value.
         */
        case VK_PRIOR: zAdjustSelection(-1024); return 0;
        /**
         * @brief Handles z adjust selection for this part of the project.
         * @return The z adjust selection value.
         */
        case VK_NEXT: zAdjustSelection(+1024); return 0;
        }
        break;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

// -----------------------------------------------------------------------------
// Texture bar.
// -----------------------------------------------------------------------------
/**
 * @brief Handles current texture bar height for this part of the project.
 * @return The current texture bar height value.
 */
static int currentTextureBarHeight()
{
    return g.textureBarExpanded ? TEXTURE_BAR_EXPANDED_HEIGHT : TEXTURE_BAR_DEFAULT_HEIGHT;
}

/**
 * @brief Handles texture size button rect for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @return The texture size button rect value.
 */
static RECT textureSizeButtonRect(HWND hwnd)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    RECT button{};
    button.left = max(8, rc.right - 104);
    button.top = 4;
    button.right = max(button.left + 1, rc.right - 8);
    button.bottom = 24;
    return button;
}

/**
 * @brief Handles toggle texture bar size for this part of the project.
 */
static void toggleTextureBarSize()
{
    g.textureBarExpanded = !g.textureBarExpanded;
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Texture browser %s.", g.textureBarExpanded ? "expanded" : "shrunk");
    if (g.main) SendMessageA(g.main, WM_SIZE, 0, 0);
    if (g.textureBar) InvalidateRect(g.textureBar, nullptr, TRUE);
}

/**
 * @brief Handles draw tile preview for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param tile ART tile index to draw or inspect.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param w The w value used by this operation.
 * @param h The h value used by this operation.
 */
static void drawTilePreview(HDC hdc, short tile, int x, int y, int w, int h)
{
    if (tile < 0 || tile >= MAXTILES || tilesizx[tile] <= 0 || tilesizy[tile] <= 0)
    {
        /**
         * @brief Handles rectangle for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @param w The w value used by this operation.
         * @param h The h value used by this operation.
         * @return The rectangle value.
         */
        Rectangle(hdc, x, y, x + w, y + h);
        return;
    }
    if (!waloff[tile]) loadtile(tile);
    const unsigned char* src = reinterpret_cast<const unsigned char*>(static_cast<std::intptr_t>(waloff[tile]));
    if (!src) return;

    const int tw = tilesizx[tile];
    const int th = tilesizy[tile];
    BITMAPINFO bmi{};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = w;
    bmi.bmiHeader.biHeight = -h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    /**
     * @brief Handles pixels for this part of the project.
     * @param h The h value used by this operation.
     * @param xff000000u The xff000000u value used by this operation.
     * @return The pixels value.
     */
    std::vector<std::uint32_t> pixels(static_cast<size_t>(w) * h, 0xff000000u);

    for (int py = 0; py < h; ++py)
    {
        int sy = py * th / max(1, h);
        for (int px = 0; px < w; ++px)
        {
            int sx = px * tw / max(1, w);
            unsigned char idx = src[sx * th + sy]; // ART is column-major.
            std::uint8_t r, gr, b;
            if (idx == 255)
            {
                const bool chk = (((px >> 3) ^ (py >> 3)) & 1) != 0;
                r = gr = b = chk ? 48 : 24;
            }
            else
            {
                r = static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 0]) << 2);
                gr = static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 1]) << 2);
                b = static_cast<std::uint8_t>(static_cast<unsigned char>(palette[idx * 3 + 2]) << 2);
            }
            pixels[static_cast<size_t>(py) * w + px] = 0xff000000u | (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(gr) << 8) | b;
        }
    }

    /**
     * @brief Handles stretch di bits for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param x The x value used by this operation.
     * @param y The y value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param bmi The bmi value used by this operation.
     * @param DIB_RGB_COLORS The dib_rgb_colors value used by this operation.
     * @param SRCCOPY The srccopy value used by this operation.
     * @return The stretch di bits value.
     */
    StretchDIBits(hdc, x, y, w, h, 0, 0, w, h, pixels.data(), &bmi, DIB_RGB_COLORS, SRCCOPY);
}

/**
 * @brief Handles draw texture bar for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param hdc The hdc value used by this operation.
 */
static void drawTextureBar(HWND hwnd, HDC hdc)
{
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    RECT rc{}; GetClientRect(hwnd, &rc);
    HBRUSH bg = CreateSolidBrush(RGB(26, 26, 30));
    /**
     * @brief Handles fill rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param bg The bg value used by this operation.
     * @return The fill rect value.
     */
    FillRect(hdc, &rc, bg);
    /**
     * @brief Handles delete object for this part of the project.
     * @param bg The bg value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(bg);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(hdc, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(hdc, RGB(235, 235, 240));
    char top[512];
    std::snprintf(top, sizeof(top), "Tile %d   %dx%d   %s", g.selectedTile,
        (g.selectedTile >= 0 && g.selectedTile < MAXTILES) ? tilesizx[g.selectedTile] : 0,
        (g.selectedTile >= 0 && g.selectedTile < MAXTILES) ? tilesizy[g.selectedTile] : 0,
        /**
         * @brief Handles c_str for this part of the project.
         * @return The c_str value.
         */
        g.status.c_str());

    /**
     * @brief Handles max for this part of the project.
     * @return The max value.
     */
    RECT clipText{ 8, 5, max(8, rc.right - 114), 24 };
    /**
     * @brief Draws text a using the supplied position and size.
     * @param hdc The hdc value used by this operation.
     * @param top The top value used by this operation.
     * @param clipText The clip text value used by this operation.
     * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(hdc, top, -1, &clipText, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);

    RECT sizeButton = textureSizeButtonRect(hwnd);
    HBRUSH buttonBg = CreateSolidBrush(RGB(54, 56, 64));
    /**
     * @brief Handles fill rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param sizeButton The size button value used by this operation.
     * @param buttonBg The button bg value used by this operation.
     * @return The fill rect value.
     */
    FillRect(hdc, &sizeButton, buttonBg);
    /**
     * @brief Handles delete object for this part of the project.
     * @param buttonBg The button bg value used by this operation.
     * @return The delete object value.
     */
    DeleteObject(buttonBg);
    /**
     * @brief Handles frame rect for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param sizeButton The size button value used by this operation.
     * @return The frame rect value.
     */
    FrameRect(hdc, &sizeButton, reinterpret_cast<HBRUSH>(GetStockObject(GRAY_BRUSH)));
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(hdc, RGB(245, 245, 245));
    const char* sizeText = g.textureBarExpanded ? "Shrink" : "Expand";
    /**
     * @brief Draws text a using the supplied position and size.
     * @param hdc The hdc value used by this operation.
     * @param sizeText The size text value used by this operation.
     * @param sizeButton The size button value used by this operation.
     * @param DT_SINGLELINE The dt_singleline value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(hdc, sizeText, -1, &sizeButton, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    const int y0 = 28;
    const int rows = max(1, (rc.bottom - y0) / TILE_CELL);
    const int cols = max(1, rc.right / TILE_CELL);
    const int visible = rows * cols;
    g.tileScroll = clamp_int(g.tileScroll, 0, max(0, static_cast<int>(g.tileList.size()) - visible));

    HFONT oldFont = reinterpret_cast<HFONT>(SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT)));
    for (int i = 0; i < visible; ++i)
    {
        const int idx = g.tileScroll + i;
        if (idx < 0 || idx >= static_cast<int>(g.tileList.size())) break;
        const short tile = g.tileList[idx];
        const int col = i % cols;
        const int row = i / cols;
        const int x = col * TILE_CELL + 4;
        const int y = y0 + row * TILE_CELL + 2;
        RECT cell{ x - 2, y - 2, x + TILE_CELL - 6, y + TILE_CELL - 4 };
        HBRUSH cellBg = CreateSolidBrush(tile == g.selectedTile ? RGB(80, 80, 40) : RGB(42, 42, 48));
        /**
         * @brief Handles fill rect for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param cell The cell value used by this operation.
         * @param cellBg The cell bg value used by this operation.
         * @return The fill rect value.
         */
        FillRect(hdc, &cell, cellBg);
        /**
         * @brief Handles delete object for this part of the project.
         * @param cellBg The cell bg value used by this operation.
         * @return The delete object value.
         */
        DeleteObject(cellBg);
        /**
         * @brief Handles draw tile preview for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @param TILE_PREVIEW The tile_preview value used by this operation.
         * @param TILE_PREVIEW The tile_preview value used by this operation.
         * @return The draw tile preview value.
         */
        drawTilePreview(hdc, tile, x + 4, y + 4, TILE_PREVIEW, TILE_PREVIEW);
        char label[32]; std::snprintf(label, sizeof(label), "%d", tile);
        /**
         * @brief Sets the text color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param tile ART tile index to draw or inspect.
         * @return The set text color value.
         */
        SetTextColor(hdc, tile == g.selectedTile ? RGB(255, 255, 120) : RGB(210, 210, 210));
        /**
         * @brief Handles text out a for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param label The label value used by this operation.
         * @return The text out a value.
         */
        TextOutA(hdc, x + 4, y + TILE_PREVIEW + 6, label, static_cast<int>(std::strlen(label)));
    }
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldFont The old font value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldFont);
}

/**
 * @brief Handles texture bar proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The texture bar proc value.
 */
static LRESULT CALLBACK TextureBarProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw texture bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw texture bar value.
         */
        drawTextureBar(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
    {
        /**
         * @brief Returns the current client rect.
         * @param hwnd The hwnd value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        RECT rc{}; GetClientRect(hwnd, &rc);
        const int y0 = 28;
        const int x = GET_X_LPARAM(lp);
        const int y = GET_Y_LPARAM(lp);
        POINT pt{ x, y };
        RECT sizeButton = textureSizeButtonRect(hwnd);
        if (PtInRect(&sizeButton, pt))
        {
            /**
             * @brief Handles toggle texture bar size for this part of the project.
             * @return The toggle texture bar size value.
             */
            toggleTextureBarSize();
            return 0;
        }
        if (y < y0) return 0;
        const int cols = max(1, rc.right / TILE_CELL);
        const int col = x / TILE_CELL;
        const int row = (y - y0) / TILE_CELL;
        const int idx = g.tileScroll + row * cols + col;
        if (idx >= 0 && idx < static_cast<int>(g.tileList.size()))
        {
            g.selectedTile = g.tileList[idx];

            const bool clickAppliesToSelection = selectedSurfaceValid() &&
                (g.sel.stat == SS_FLOOR || g.sel.stat == SS_CEILING || g.sel.stat == SS_SPRITE);
            if (clickAppliesToSelection)
            {
                const bool changed = setSelectedPicDirect(g.selectedTile);
                if (changed) setDirty();
                /**
                 * @brief Handles update inspector for this part of the project.
                 * @return The update inspector value.
                 */
                updateInspector();
                /**
                 * @brief Handles set status for this part of the project.
                 * @param selectedTile The selected tile value used by this operation.
                 * @return The set status value.
                 */
                setStatus("Applied tile %d to %s.", g.selectedTile, selectedSurfaceName());
                /**
                 * @brief Handles refresh all views for this part of the project.
                 * @return The refresh all views value.
                 */
                refreshAllViews();
            }
            else
            {
                /**
                 * @brief Handles set status for this part of the project.
                 * @param selectedTile The selected tile value used by this operation.
                 * @return The set status value.
                 */
                setStatus("Selected tile %d. Press V or Ctrl-click an object to apply.", g.selectedTile);
                /**
                 * @brief Handles invalidate rect for this part of the project.
                 * @param hwnd The hwnd value used by this operation.
                 * @param nullptr The nullptr value used by this operation.
                 * @param FALSE The false value used by this operation.
                 * @return The invalidate rect value.
                 */
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            /**
             * @brief Handles update tile art panel for this part of the project.
             * @return The update tile art panel value.
             */
            updateTileArtPanel();
        }
        return 0;
    }
    case WM_RBUTTONDOWN:
        /**
         * @brief Handles send message for this part of the project.
         * @param main The main value used by this operation.
         * @param WM_COMMAND The wm_command value used by this operation.
         * @param M_TEXTURE_GOTO The m_texture_goto value used by this operation.
         * @return The send message value.
         */
        SendMessage(g.main, WM_COMMAND, ids::M_TEXTURE_GOTO, 0);
        return 0;
    case WM_MOUSEWHEEL:
    {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        g.tileScroll += (delta < 0) ? 4 : -4;
        g.tileScroll = clamp_int(g.tileScroll, 0, max(0, static_cast<int>(g.tileList.size()) - 1));
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param FALSE The false value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, FALSE);
        return 0;
    }
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

// -----------------------------------------------------------------------------
// Tile art import/export panel.
// -----------------------------------------------------------------------------
/**
 * @brief Handles set default gui font for this part of the project.
 * @param h The h value used by this operation.
 */
static void setDefaultGuiFont(HWND h)
{
    if (h) SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), TRUE);
}

/**
 * @brief Handles make tile art control for this part of the project.
 * @param parent The parent value used by this operation.
 * @param cls The cls value used by this operation.
 * @param text The text value used by this operation.
 * @param style The style value used by this operation.
 * @param exStyle The ex style value used by this operation.
 * @param id The id value used by this operation.
 * @return The make tile art control value.
 */
static HWND makeTileArtControl(HWND parent, const char* cls, const char* text, DWORD style, DWORD exStyle, int id)
{
    if (cls && std::strcmp(cls, "BUTTON") == 0) style |= BS_OWNERDRAW;
    HWND h = CreateWindowExA(exStyle, cls, text ? text : "", WS_CHILD | WS_VISIBLE | style,
        0, 0, 10, 10, parent, reinterpret_cast<HMENU>(id), g.inst, nullptr);
    /**
     * @brief Handles set default gui font for this part of the project.
     * @param h The h value used by this operation.
     * @return The set default gui font value.
     */
    setDefaultGuiFont(h);
    return h;
}

/**
 * @brief Handles widen ansi for this part of the project.
 * @param s The s value used by this operation.
 * @return The widen ansi value.
 */
static std::wstring widenAnsi(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int needed = MultiByteToWideChar(CP_ACP, 0, s.c_str(), -1, nullptr, 0);
    if (needed <= 0) return std::wstring();
    /**
     * @brief Handles out for this part of the project.
     * @return The out value.
     */
    std::wstring out(static_cast<size_t>(needed), L'\0');
    /**
     * @brief Handles multi byte to wide char for this part of the project.
     * @param CP_ACP The cp_acp value used by this operation.
     * @param out The out value used by this operation.
     * @param needed The needed value used by this operation.
     * @return The multi byte to wide char value.
     */
    MultiByteToWideChar(CP_ACP, 0, s.c_str(), -1, &out[0], needed);
    if (!out.empty() && out[out.size() - 1] == L'\0') out.resize(out.size() - 1);
    return out;
}

/**
 * @brief Handles get png encoder clsid for this part of the project.
 * @param clsid The clsid value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool getPngEncoderClsid(CLSID& clsid)
{
    UINT num = 0, bytes = 0;
    if (Gdiplus::GetImageEncodersSize(&num, &bytes) != Gdiplus::Ok || bytes == 0) return false;
    /**
     * @brief Handles buffer for this part of the project.
     * @param bytes The bytes value used by this operation.
     * @return The buffer value.
     */
    std::vector<unsigned char> buffer(bytes);
    Gdiplus::ImageCodecInfo* info = reinterpret_cast<Gdiplus::ImageCodecInfo*>(buffer.data());
    if (Gdiplus::GetImageEncoders(num, bytes, info) != Gdiplus::Ok) return false;
    for (UINT i = 0; i < num; ++i)
    {
        if (std::wcscmp(info[i].MimeType, L"image/png") == 0)
        {
            clsid = info[i].Clsid;
            return true;
        }
    }
    return false;
}

/**
 * @brief Handles prompt for duke grp path for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptForDukeGrpPath()
{
    char file[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "Duke Nukem 3D GRP (DUKE3D.GRP)\0DUKE3D.GRP;duke3d.grp\0BUILD group files (*.grp)\0*.grp\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "grp";
    if (!GetOpenFileNameA(&ofn)) return false;

    g.dukeGrpPath = fullPathOf(file);
    g.grpEditPath = g.dukeGrpPath;
    if (g.grpExportPath.empty()) g.grpExportPath = pathJoin(pathDirectory(g.grpEditPath), "grp_export");
    /**
     * @brief Handles update grp edit panel for this part of the project.
     * @return The update grp edit panel value.
     */
    updateGrpEditPanel();
    if (!loadPaletteFromGrp(g.dukeGrpPath.c_str()))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONWARNING The mb_iconwarning value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "The selected GRP did not contain a readable PALETTE.DAT.", "Tile art", MB_ICONWARNING);
    }
    /**
     * @brief Handles update tile art panel for this part of the project.
     * @return The update tile art panel value.
     */
    updateTileArtPanel();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles ensure duke grp path for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ensureDukeGrpPath()
{
    if (!g.dukeGrpPath.empty() && fileExistsA(g.dukeGrpPath.c_str())) return true;
    if (!g.boardGrpPath.empty() && fileExistsA(g.boardGrpPath.c_str()))
    {
        g.dukeGrpPath = fullPathOf(g.boardGrpPath.c_str());
        /**
         * @brief Handles load palette from grp for this part of the project.
         * @return The load palette from grp value.
         */
        loadPaletteFromGrp(g.dukeGrpPath.c_str());
        return true;
    }
    if (fileExistsA("DUKE3D.GRP"))
    {
        g.dukeGrpPath = fullPathOf("DUKE3D.GRP");
        /**
         * @brief Handles load palette from grp for this part of the project.
         * @return The load palette from grp value.
         */
        loadPaletteFromGrp(g.dukeGrpPath.c_str());
        return true;
    }
    if (fileExistsA("duke3d.grp"))
    {
        g.dukeGrpPath = fullPathOf("duke3d.grp");
        /**
         * @brief Handles load palette from grp for this part of the project.
         * @return The load palette from grp value.
         */
        loadPaletteFromGrp(g.dukeGrpPath.c_str());
        return true;
    }
    return promptForDukeGrpPath();
}

/**
 * @brief Handles art save folder for this part of the project.
 * @return The art save folder value.
 */
static std::string artSaveFolder()
{
    if (!ensureDukeGrpPath()) return std::string();
    return pathDirectory(g.dukeGrpPath);
}

/**
 * @brief Handles read tile art tile number for this part of the project.
 * @param tile ART tile index to draw or inspect.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readTileArtTileNumber(short& tile)
{
    char buf[64] = {};
    if (!g.artTileEdit) { tile = g.selectedTile; return true; }
    /**
     * @brief Returns the current window text a.
     * @param artTileEdit The art tile edit value used by this operation.
     * @param buf The buf value used by this operation.
     * @return The get window text a value.
     */
    GetWindowTextA(g.artTileEdit, buf, sizeof(buf));
    char* end = nullptr;
    long value = std::strtol(buf, &end, 0);
    while (end && (*end == ' ' || *end == '\t')) ++end;
    if (!buf[0] || !end || *end != 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Tile number must be a valid number.", "Tile art", MB_ICONERROR);
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param artTileEdit The art tile edit value used by this operation.
         * @return The set focus value.
         */
        SetFocus(g.artTileEdit);
        return false;
    }
    value = clamp_long(value, 0, MAXTILES - 1);
    tile = static_cast<short>(value);
    return true;
}

/**
 * @brief Handles update tile art panel for this part of the project.
 */
static void updateTileArtPanel()
{
    if (!g.tileArt) return;

    if (g.artTileEdit)
    {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%d", g.selectedTile);
        /**
         * @brief Sets the window text a to the value supplied by the caller.
         * @param artTileEdit The art tile edit value used by this operation.
         * @param buf The buf value used by this operation.
         * @return The set window text a value.
         */
        SetWindowTextA(g.artTileEdit, buf);
    }

    if (g.artStatusLabel)
    {
        char text[512];
        const std::string grp = g.dukeGrpPath.empty() ? std::string("No DUKE3D.GRP selected") : pathBaseNameString(g.dukeGrpPath);
        const bool dirty = g.artDirty;
        std::snprintf(text, sizeof(text), "Tile %d   %dx%d   %s   GRP: %s",
            g.selectedTile,
            (g.selectedTile >= 0 && g.selectedTile < MAXTILES) ? tilesizx[g.selectedTile] : 0,
            (g.selectedTile >= 0 && g.selectedTile < MAXTILES) ? tilesizy[g.selectedTile] : 0,
            dirty ? "unsaved ART changes" : "ART saved",
            /**
             * @brief Handles c_str for this part of the project.
             * @return The c_str value.
             */
            grp.c_str());
        /**
         * @brief Sets the window text a to the value supplied by the caller.
         * @param artStatusLabel The art status label value used by this operation.
         * @param text The text value used by this operation.
         * @return The set window text a value.
         */
        SetWindowTextA(g.artStatusLabel, text);
    }
    /**
     * @brief Handles invalidate rect for this part of the project.
     * @param tileArt The tile art value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param FALSE The false value used by this operation.
     * @return The invalidate rect value.
     */
    InvalidateRect(g.tileArt, nullptr, FALSE);
}

/**
 * @brief Handles nearest duke palette index for this part of the project.
 * @param r The r value used by this operation.
 * @param gr The gr value used by this operation.
 * @param b The b value used by this operation.
 * @return The nearest duke palette index value.
 */
static unsigned char nearestDukePaletteIndex(std::uint8_t r, std::uint8_t gr, std::uint8_t b)
{
    int best = 0;
    long bestDist = 0x7fffffffL;
    // Index 255 is treated as transparent in Build art, so keep it for alpha.
    for (int i = 0; i < 255; ++i)
    {
        const int pr = static_cast<unsigned char>(palette[i * 3 + 0]) << 2;
        const int pg = static_cast<unsigned char>(palette[i * 3 + 1]) << 2;
        const int pb = static_cast<unsigned char>(palette[i * 3 + 2]) << 2;
        const long dr = static_cast<long>(r) - pr;
        const long dg = static_cast<long>(gr) - pg;
        const long db = static_cast<long>(b) - pb;
        const long d = dr * dr + dg * dg + db * db;
        if (d < bestDist)
        {
            bestDist = d;
            best = i;
            if (d == 0) break;
        }
    }
    return static_cast<unsigned char>(best);
}

/**
 * @brief Handles set tile pixels from indexed for this part of the project.
 * @param tile ART tile index to draw or inspect.
 * @param w The w value used by this operation.
 * @param h The h value used by this operation.
 * @param pixels The pixels value used by this operation.
 * @param dirty The dirty value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool setTilePixelsFromIndexed(short tile, int w, int h, const std::vector<unsigned char>& pixels, bool dirty)
{
    if (tile < 0 || tile >= MAXTILES || w <= 0 || h <= 0 || w > 32767 || h > 32767) return false;
    if (pixels.size() != static_cast<size_t>(w) * static_cast<size_t>(h)) return false;

    TileOverride& ov = g.tileOverrides[tile];
    ov.pixels = pixels;
    ov.w = static_cast<short>(w);
    ov.h = static_cast<short>(h);
    ov.picanmValue = picanm[tile];
    ov.dirty = ov.dirty || dirty;

    tilesizx[tile] = ov.w;
    tilesizy[tile] = ov.h;
    picanm[tile] = ov.picanmValue;
    waloff[tile] = static_cast<long>(reinterpret_cast<std::intptr_t>(ov.pixels.data()));

    g.selectedTile = tile;
    /**
     * @brief Handles refresh tile list for this part of the project.
     * @return The refresh tile list value.
     */
    refreshTileList();
    /**
     * @brief Handles center texture bar on selected for this part of the project.
     * @return The center texture bar on selected value.
     */
    centerTextureBarOnSelected();
    if (dirty) setArtDirty(true);
    /**
     * @brief Handles update tile art panel for this part of the project.
     * @return The update tile art panel value.
     */
    updateTileArtPanel();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
    return true;
}

/**
 * @brief Handles import selected tile from png for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool importSelectedTileFromPng()
{
    if (!g.gdiplusToken)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param available The available value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Windows GDI+ is not available, so PNG import cannot run.", "Import tile", MB_ICONERROR);
        return false;
    }
    short tile = g.selectedTile;
    if (!readTileArtTileNumber(tile)) return false;
    if (!ensureDukeGrpPath()) return false;
    /**
     * @brief Handles load palette from grp for this part of the project.
     * @return The load palette from grp value.
     */
    loadPaletteFromGrp(g.dukeGrpPath.c_str());

    char file[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "PNG images (*.png)\0*.png\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "png";
    if (!GetOpenFileNameA(&ofn)) return false;

    std::wstring wide = widenAnsi(file);
    /**
     * @brief Handles bmp for this part of the project.
     * @return The bmp value.
     */
    Gdiplus::Bitmap bmp(wide.c_str());
    if (bmp.GetLastStatus() != Gdiplus::Ok || bmp.GetWidth() == 0 || bmp.GetHeight() == 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not load that PNG image.", "Import tile", MB_ICONERROR);
        return false;
    }
    if (bmp.GetWidth() > 4096 || bmp.GetHeight() > 4096)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "That PNG is too large for this editor tile import path.", "Import tile", MB_ICONERROR);
        return false;
    }

    const int w = static_cast<int>(bmp.GetWidth());
    const int h = static_cast<int>(bmp.GetHeight());
    /**
     * @brief Handles indexed for this part of the project.
     * @param h The h value used by this operation.
     * @return The indexed value.
     */
    std::vector<unsigned char> indexed(static_cast<size_t>(w) * h, 255);
    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            Gdiplus::Color c;
            /**
             * @brief Returns the current pixel.
             * @param x The x value used by this operation.
             * @param y The y value used by this operation.
             * @param c The c value used by this operation.
             * @return The get pixel value.
             */
            bmp.GetPixel(x, y, &c);
            const unsigned char idx = (c.GetA() < 128) ? 255 : nearestDukePaletteIndex(c.GetR(), c.GetG(), c.GetB());
            indexed[static_cast<size_t>(x) * h + y] = idx; // ART column-major.
        }
    }

    if (!setTilePixelsFromIndexed(tile, w, h, indexed, true))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not apply the PNG to that tile.", "Import tile", MB_ICONERROR);
        return false;
    }

    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Imported PNG into tile %d. Use File > Save or Save ART files to write TILES%03d.ART next to the GRP.", tile, tile / 256);
    return true;
}

/**
 * @brief Handles export selected tile to png for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool exportSelectedTileToPng()
{
    if (!g.gdiplusToken)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param available The available value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Windows GDI+ is not available, so PNG export cannot run.", "Export tile", MB_ICONERROR);
        return false;
    }
    short tile = g.selectedTile;
    if (!readTileArtTileNumber(tile)) return false;
    g.selectedTile = tile;
    /**
     * @brief Handles center texture bar on selected for this part of the project.
     * @return The center texture bar on selected value.
     */
    centerTextureBarOnSelected();
    if (tile < 0 || tile >= MAXTILES || tilesizx[tile] <= 0 || tilesizy[tile] <= 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONINFORMATION The mb_iconinformation value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "That tile is empty.", "Export tile", MB_ICONINFORMATION);
        return false;
    }
    if (!waloff[tile]) loadtile(tile);
    const unsigned char* src = reinterpret_cast<const unsigned char*>(static_cast<std::intptr_t>(waloff[tile]));
    if (!src)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not load that tile's art data.", "Export tile", MB_ICONERROR);
        return false;
    }

    char defaultName[MAX_PATH] = {};
    std::snprintf(defaultName, sizeof(defaultName), "tile%04d.png", tile);
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "PNG images (*.png)\0*.png\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = defaultName;
    ofn.nMaxFile = sizeof(defaultName);
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "png";
    if (!GetSaveFileNameA(&ofn)) return false;

    const int w = tilesizx[tile];
    const int h = tilesizy[tile];
    /**
     * @brief Handles out for this part of the project.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param PixelFormat32bppARGB The pixel format32bpp argb value used by this operation.
     * @return The out value.
     */
    Gdiplus::Bitmap out(w, h, PixelFormat32bppARGB);
    for (int y = 0; y < h; ++y)
    {
        for (int x = 0; x < w; ++x)
        {
            const unsigned char idx = src[static_cast<size_t>(x) * h + y];
            if (idx == 255)
            {
                /**
                 * @brief Sets the pixel to the value supplied by the caller.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The set pixel value.
                 */
                out.SetPixel(x, y, Gdiplus::Color(0, 0, 0, 0));
            }
            else
            {
                const BYTE r = static_cast<BYTE>(static_cast<unsigned char>(palette[idx * 3 + 0]) << 2);
                const BYTE gr = static_cast<BYTE>(static_cast<unsigned char>(palette[idx * 3 + 1]) << 2);
                const BYTE b = static_cast<BYTE>(static_cast<unsigned char>(palette[idx * 3 + 2]) << 2);
                /**
                 * @brief Sets the pixel to the value supplied by the caller.
                 * @param x The x value used by this operation.
                 * @param y The y value used by this operation.
                 * @return The set pixel value.
                 */
                out.SetPixel(x, y, Gdiplus::Color(255, r, gr, b));
            }
        }
    }

    CLSID pngClsid{};
    if (!getPngEncoderClsid(pngClsid))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not find the Windows PNG encoder.", "Export tile", MB_ICONERROR);
        return false;
    }
    std::wstring wide = widenAnsi(defaultName);
    if (out.Save(wide.c_str(), &pngClsid, nullptr) != Gdiplus::Ok)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not save the PNG file.", "Export tile", MB_ICONERROR);
        return false;
    }

    /**
     * @brief Handles set status for this part of the project.
     * @param tile ART tile index to draw or inspect.
     * @return The set status value.
     */
    setStatus("Exported tile %d to PNG.", tile);
    return true;
}

/**
 * @brief Handles write le16 for this part of the project.
 * @param f The f value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool writeLe16(FILE* f, int value)
{
    unsigned char b[2] = {
        static_cast<unsigned char>(value & 255),
        static_cast<unsigned char>((value >> 8) & 255)
    };
    return std::fwrite(b, 1, 2, f) == 2;
}

/**
 * @brief Handles write le32 for this part of the project.
 * @param f The f value used by this operation.
 * @param value Value to set or check.
 * @return true when the operation succeeds; otherwise false.
 */
static bool writeLe32(FILE* f, long value)
{
    const std::uint32_t v = static_cast<std::uint32_t>(value);
    unsigned char b[4] = {
        static_cast<unsigned char>(v & 255),
        static_cast<unsigned char>((v >> 8) & 255),
        static_cast<unsigned char>((v >> 16) & 255),
        static_cast<unsigned char>((v >> 24) & 255)
    };
    return std::fwrite(b, 1, 4, f) == 4;
}

// -----------------------------------------------------------------------------
// GRP editor panel helpers.
// -----------------------------------------------------------------------------
/**
 * @brief Handles directory exists a for this part of the project.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool directoryExistsA(const char* path)
{
    if (!path || !path[0]) return false;
    const DWORD attr = GetFileAttributesA(path);
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

/**
 * @brief Handles ensure directory tree a for this part of the project.
 * @param folder The folder value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ensureDirectoryTreeA(const std::string& folder)
{
    if (folder.empty()) return false;
    if (directoryExistsA(folder.c_str())) return true;

    std::string path = folder;
    std::replace(path.begin(), path.end(), '/', '\\');
    while (!path.empty() && (path[path.size() - 1] == '\\' || path[path.size() - 1] == '/'))
        /**
         * @brief Handles resize for this part of the project.
         * @return The resize value.
         */
        path.resize(path.size() - 1);
    if (path.empty()) return false;

    size_t start = 0;
    if (path.size() >= 2 && path[1] == ':') start = 2;
    if (path.size() >= 2 && path[0] == '\\' && path[1] == '\\')
    {
        size_t server = path.find('\\', 2);
        if (server != std::string::npos)
        {
            size_t share = path.find('\\', server + 1);
            if (share != std::string::npos) start = share;
        }
    }

    for (size_t pos = path.find('\\', start + 1); pos != std::string::npos; pos = path.find('\\', pos + 1))
    {
        const std::string part = path.substr(0, pos);
        if (!part.empty() && !directoryExistsA(part.c_str()))
            /**
             * @brief Creates a new directory a and returns it to the caller.
             * @param nullptr The nullptr value used by this operation.
             * @return The create directory a value.
             */
            CreateDirectoryA(part.c_str(), nullptr);
    }

    if (directoryExistsA(path.c_str())) return true;
    if (CreateDirectoryA(path.c_str(), nullptr)) return true;
    return GetLastError() == ERROR_ALREADY_EXISTS && directoryExistsA(path.c_str());
}

/**
 * @brief Handles read file bytes a for this part of the project.
 * @param path File path used by this operation.
 * @param bytes The bytes value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readFileBytesA(const std::string& path, std::vector<unsigned char>& bytes)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    bytes.clear();
    HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    LARGE_INTEGER size{};
    if (!GetFileSizeEx(h, &size) || size.QuadPart < 0 || size.QuadPart > 0xffffffffll)
    {
        /**
         * @brief Handles close handle for this part of the project.
         * @param h The h value used by this operation.
         * @return The close handle value.
         */
        CloseHandle(h);
        return false;
    }

    /**
     * @brief Handles resize for this part of the project.
     * @return The resize value.
     */
    bytes.resize(static_cast<size_t>(size.QuadPart));
    size_t offset = 0;
    while (offset < bytes.size())
    {
        const DWORD want = static_cast<DWORD>(std::min<size_t>(64 * 1024, bytes.size() - offset));
        DWORD got = 0;
        if (!ReadFile(h, bytes.data() + offset, want, &got, nullptr) || got == 0)
        {
            /**
             * @brief Handles close handle for this part of the project.
             * @param h The h value used by this operation.
             * @return The close handle value.
             */
            CloseHandle(h);
            /**
             * @brief Handles clear for this part of the project.
             * @return The clear value.
             */
            bytes.clear();
            return false;
        }
        offset += got;
    }

    /**
     * @brief Handles close handle for this part of the project.
     * @param h The h value used by this operation.
     * @return The close handle value.
     */
    CloseHandle(h);
    return true;
}

/**
 * @brief Handles write file bytes a for this part of the project.
 * @param path File path used by this operation.
 * @param bytes The bytes value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool writeFileBytesA(const std::string& path, const std::vector<unsigned char>& bytes)
{
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") != 0 || !f) return false;
    const bool ok = bytes.empty() || std::fwrite(bytes.data(), 1, bytes.size(), f) == bytes.size();
    std::fclose(f);
    if (!ok) DeleteFileA(path.c_str());
    return ok;
}

/**
 * @brief Handles sanitize grp entry name for this part of the project.
 * @param sourcePath The source path value used by this operation.
 * @return The sanitize grp entry name value.
 */
static std::string sanitizeGrpEntryName(const std::string& sourcePath)
{
    std::string name = pathBaseNameString(sourcePath);
    if (name.empty()) name = "IMPORT.BIN";

    for (char& ch : name)
    {
        if (ch >= 'a' && ch <= 'z') ch = static_cast<char>(ch - 'a' + 'A');
        if (ch == '<' || ch == '>' || ch == ':' || ch == '"' || ch == '/' || ch == '\\' ||
            ch == '|' || ch == '?' || ch == '*' || static_cast<unsigned char>(ch) < 32)
            ch = '_';
    }

    if (name.size() > 12) name.resize(12);
    while (!name.empty() && name[name.size() - 1] == ' ') name.resize(name.size() - 1);
    if (name.empty()) name = "IMPORT.BIN";
    return name;
}

/**
 * @brief Handles default grp export path for this part of the project.
 * @return The default grp export path value.
 */
static std::string defaultGrpExportPath()
{
    std::string base;
    if (!g.grpEditPath.empty()) base = pathDirectory(g.grpEditPath);
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.dukeGrpPath.empty()) base = pathDirectory(g.dukeGrpPath);
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.boardGrpPath.empty()) base = pathDirectory(g.boardGrpPath);
    else base = moduleDirectory();
    return pathJoin(base, "grp_export");
}

/**
 * @brief Handles sync grp export path from edit for this part of the project.
 */
static void syncGrpExportPathFromEdit()
{
    if (!g.grpExportPathEdit) return;
    char buf[MAX_PATH * 2] = {};
    /**
     * @brief Returns the current window text a.
     * @param grpExportPathEdit The grp export path edit value used by this operation.
     * @param buf The buf value used by this operation.
     * @return The get window text a value.
     */
    GetWindowTextA(g.grpExportPathEdit, buf, sizeof(buf));
    if (buf[0]) g.grpExportPath = buf;
}

/**
 * @brief Handles prompt select grp for editor for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptSelectGrpForEditor()
{
    char file[MAX_PATH] = "";
    if (!g.grpEditPath.empty())
        std::strncpy(file, g.grpEditPath.c_str(), sizeof(file) - 1);
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.dukeGrpPath.empty())
        std::strncpy(file, g.dukeGrpPath.c_str(), sizeof(file) - 1);

    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "BUILD group files (*.grp)\0*.grp\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "grp";
    if (!GetOpenFileNameA(&ofn)) return false;

    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(file, entries))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not read that GRP file. Make sure it is a Ken Silverman BUILD .grp file.", "GRP Edit", MB_ICONERROR);
        return false;
    }

    g.grpEditPath = fullPathOf(file);
    if (g.dukeGrpPath.empty()) g.dukeGrpPath = g.grpEditPath;
    if (g.grpExportPath.empty()) g.grpExportPath = defaultGrpExportPath();
    /**
     * @brief Handles load palette from grp for this part of the project.
     * @return The load palette from grp value.
     */
    loadPaletteFromGrp(g.grpEditPath.c_str());
    /**
     * @brief Handles update grp edit panel for this part of the project.
     * @return The update grp edit panel value.
     */
    updateGrpEditPanel();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("GRP editor opened %s.", pathBaseNameString(g.grpEditPath).c_str());
    return true;
}

/**
 * @brief Handles ensure grp editor path for this part of the project.
 * @param prompt The prompt value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool ensureGrpEditorPath(bool prompt)
{
    if (!g.grpEditPath.empty() && fileExistsA(g.grpEditPath.c_str())) return true;

    if (!g.dukeGrpPath.empty() && fileExistsA(g.dukeGrpPath.c_str()))
    {
        g.grpEditPath = g.dukeGrpPath;
        if (g.grpExportPath.empty()) g.grpExportPath = defaultGrpExportPath();
        /**
         * @brief Handles update grp edit panel for this part of the project.
         * @return The update grp edit panel value.
         */
        updateGrpEditPanel();
        return true;
    }

    if (!g.boardGrpPath.empty() && fileExistsA(g.boardGrpPath.c_str()))
    {
        g.grpEditPath = g.boardGrpPath;
        if (g.grpExportPath.empty()) g.grpExportPath = defaultGrpExportPath();
        /**
         * @brief Handles update grp edit panel for this part of the project.
         * @return The update grp edit panel value.
         */
        updateGrpEditPanel();
        return true;
    }

    return prompt ? promptSelectGrpForEditor() : false;
}

/**
 * @brief Handles update grp edit panel for this part of the project.
 */
static void updateGrpEditPanel()
{
    if (!g.grpEdit) return;

    if (g.grpExportPath.empty()) g.grpExportPath = defaultGrpExportPath();
    if (g.grpExportPathEdit) SetWindowTextA(g.grpExportPathEdit, g.grpExportPath.c_str());

    if (g.grpPathLabel)
    {
        char text[MAX_PATH * 2] = {};
        if (!g.grpEditPath.empty())
            std::snprintf(text, sizeof(text), "GRP: %s", g.grpEditPath.c_str());
        else
            std::snprintf(text, sizeof(text), "GRP: no file selected");
        /**
         * @brief Sets the window text a to the value supplied by the caller.
         * @param grpPathLabel The grp path label value used by this operation.
         * @param text The text value used by this operation.
         * @return The set window text a value.
         */
        SetWindowTextA(g.grpPathLabel, text);
    }

    if (g.grpList)
    {
        /**
         * @brief Handles send message a for this part of the project.
         * @param grpList The grp list value used by this operation.
         * @param LB_RESETCONTENT The lb_resetcontent value used by this operation.
         * @return The send message a value.
         */
        SendMessageA(g.grpList, LB_RESETCONTENT, 0, 0);
        std::vector<GrpMapEntry> entries;
        if (!g.grpEditPath.empty() && readGrpEntries(g.grpEditPath.c_str(), entries))
        {
            for (size_t i = 0; i < entries.size(); ++i)
            {
                char row[256] = {};
                std::snprintf(row, sizeof(row), "%3d  %-12s  %10u bytes", static_cast<int>(i), entries[i].name.c_str(), entries[i].size);
                /**
                 * @brief Handles send message a for this part of the project.
                 * @param grpList The grp list value used by this operation.
                 * @param LB_ADDSTRING The lb_addstring value used by this operation.
                 * @return The send message a value.
                 */
                SendMessageA(g.grpList, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(row));
            }
        }
    }

    /**
     * @brief Handles invalidate rect for this part of the project.
     * @param grpEdit The grp edit value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param FALSE The false value used by this operation.
     * @return The invalidate rect value.
     */
    InvalidateRect(g.grpEdit, nullptr, FALSE);
}

/**
 * @brief Handles prompt grp export path for this part of the project.
 * @param title The title value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptGrpExportPath(const char* title)
{
    /**
     * @brief Handles sync grp export path from edit for this part of the project.
     * @return The sync grp export path from edit value.
     */
    syncGrpExportPathFromEdit();
    std::string folder = g.grpExportPath.empty() ? defaultGrpExportPath() : g.grpExportPath;
    if (!promptString(title ? title : "GRP export path", "Export folder:", folder)) return false;
    g.grpExportPath = folder;
    if (g.grpExportPathEdit) SetWindowTextA(g.grpExportPathEdit, g.grpExportPath.c_str());
    return true;
}

/**
 * @brief Handles selected grp entry indices for this part of the project.
 * @return The selected grp entry indices value.
 */
static std::vector<int> selectedGrpEntryIndices()
{
    std::vector<int> indices;
    if (!g.grpList) return indices;

    const int selCount = static_cast<int>(SendMessageA(g.grpList, LB_GETSELCOUNT, 0, 0));
    if (selCount > 0 && selCount != LB_ERR)
    {
        /**
         * @brief Handles resize for this part of the project.
         * @param selCount The sel count value used by this operation.
         * @return The resize value.
         */
        indices.resize(selCount);
        const int got = static_cast<int>(SendMessageA(g.grpList, LB_GETSELITEMS, selCount, reinterpret_cast<LPARAM>(indices.data())));
        if (got > 0) indices.resize(got);
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        else indices.clear();
    }

    // Fallback for the listbox caret/current selection, useful on double-clicks.
    if (indices.empty())
    {
        const int sel = static_cast<int>(SendMessageA(g.grpList, LB_GETCURSEL, 0, 0));
        if (sel != LB_ERR) indices.push_back(sel);
    }

    std::sort(indices.begin(), indices.end());
    /**
     * @brief Handles erase for this part of the project.
     * @return The erase value.
     */
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
    return indices;
}

/**
 * @brief Handles extract grp entries to folder by indices for this part of the project.
 * @param requestedIndices The requested indices value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool extractGrpEntriesToFolderByIndices(const std::vector<int>& requestedIndices)
{
    if (!ensureGrpEditorPath(true)) return false;
    /**
     * @brief Handles sync grp export path from edit for this part of the project.
     * @return The sync grp export path from edit value.
     */
    syncGrpExportPathFromEdit();
    if (g.grpExportPath.empty()) g.grpExportPath = defaultGrpExportPath();
    if (!ensureDirectoryTreeA(g.grpExportPath))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not create the export folder.", "GRP Extract", MB_ICONERROR);
        return false;
    }

    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(g.grpEditPath.c_str(), entries))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not read the GRP file.", "GRP Extract", MB_ICONERROR);
        return false;
    }

    std::vector<int> indices;
    for (int index : requestedIndices)
        if (index >= 0 && index < static_cast<int>(entries.size())) indices.push_back(index);
    std::sort(indices.begin(), indices.end());
    /**
     * @brief Handles erase for this part of the project.
     * @return The erase value.
     */
    indices.erase(std::unique(indices.begin(), indices.end()), indices.end());

    if (indices.empty())
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONINFORMATION The mb_iconinformation value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Select one or more GRP entries to extract.", "GRP Extract", MB_ICONINFORMATION);
        return false;
    }

    if (indices.size() > 1)
    {
        char msg[512] = {};
        std::snprintf(msg, sizeof(msg), "Extract %d selected GRP entr%s to:\r\n%s\r\n\r\nExisting files with the same names will ask before being overwritten.",
            static_cast<int>(indices.size()), indices.size() == 1 ? "y" : "ies", g.grpExportPath.c_str());
        if (MessageBoxA(g.main, msg, "GRP Extract", MB_ICONQUESTION | MB_YESNO) != IDYES)
            return false;
    }

    int written = 0;
    int skipped = 0;
    for (int index : indices)
    {
        std::vector<unsigned char> bytes;
        if (!readGrpEntryBytes(g.grpEditPath.c_str(), entries[index], bytes))
        {
            ++skipped;
            continue;
        }

        const std::string outPath = pathJoin(g.grpExportPath, sanitizeFileName(entries[index].name));
        if (fileExistsA(outPath.c_str()))
        {
            char msg[MAX_PATH * 2] = {};
            std::snprintf(msg, sizeof(msg), "%s already exists. Overwrite it?", outPath.c_str());
            const int r = MessageBoxA(g.main, msg, "GRP Extract", MB_ICONQUESTION | MB_YESNOCANCEL);
            if (r == IDCANCEL) break;
            if (r != IDYES)
            {
                ++skipped;
                continue;
            }
        }

        if (writeFileBytesA(outPath, bytes)) ++written;
        else ++skipped;
    }

    if (indices.size() == 1 && written == 1)
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Extracted %s to %s.", entries[indices[0]].name.c_str(), g.grpExportPath.c_str());
    else
        /**
         * @brief Handles set status for this part of the project.
         * @param written The written value used by this operation.
         * @return The set status value.
         */
        setStatus("Extracted %d of %d selected GRP entr%s to %s%s.", written, static_cast<int>(indices.size()),
            /**
             * @brief Handles size for this part of the project.
             * @return The size value.
             */
            indices.size() == 1 ? "y" : "ies", g.grpExportPath.c_str(), skipped ? " (some skipped)" : "");
    return written > 0 && skipped == 0;
}

/**
 * @brief Handles extract grp entry to folder by index for this part of the project.
 * @param index The index value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool extractGrpEntryToFolderByIndex(int index)
{
    std::vector<int> single;
    /**
     * @brief Handles push_back for this part of the project.
     * @param index The index value used by this operation.
     * @return The push_back value.
     */
    single.push_back(index);
    return extractGrpEntriesToFolderByIndices(single);
}

/**
 * @brief Handles extract all grp entries for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool extractAllGrpEntries()
{
    if (!ensureGrpEditorPath(true)) return false;
    if (!promptGrpExportPath("Extract all GRP files")) return false;
    if (!ensureDirectoryTreeA(g.grpExportPath))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not create the export folder.", "GRP Extract All", MB_ICONERROR);
        return false;
    }

    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(g.grpEditPath.c_str(), entries))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not read the GRP file.", "GRP Extract All", MB_ICONERROR);
        return false;
    }
    if (entries.empty())
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONINFORMATION The mb_iconinformation value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "That GRP has no entries.", "GRP Extract All", MB_ICONINFORMATION);
        return false;
    }

    char msg[512] = {};
    std::snprintf(msg, sizeof(msg), "Extract %d file(s) to:\r\n%s\r\n\r\nExisting files with the same names will be overwritten.",
        static_cast<int>(entries.size()), g.grpExportPath.c_str());
    if (MessageBoxA(g.main, msg, "GRP Extract All", MB_ICONQUESTION | MB_YESNO) != IDYES)
        return false;

    int written = 0;
    for (const GrpMapEntry& e : entries)
    {
        std::vector<unsigned char> bytes;
        if (!readGrpEntryBytes(g.grpEditPath.c_str(), e, bytes)) continue;
        const std::string outPath = pathJoin(g.grpExportPath, sanitizeFileName(e.name));
        if (writeFileBytesA(outPath, bytes)) ++written;
    }

    /**
     * @brief Handles set status for this part of the project.
     * @param written The written value used by this operation.
     * @return The set status value.
     */
    setStatus("Extracted %d of %d GRP file(s) to %s.", written, static_cast<int>(entries.size()), g.grpExportPath.c_str());
    return written == static_cast<int>(entries.size());
}

/**
 * @brief Handles parse multi select file buffer for this part of the project.
 * @param buffer The buffer value used by this operation.
 * @return The parse multi select file buffer value.
 */
static std::vector<std::string> parseMultiSelectFileBuffer(const char* buffer)
{
    std::vector<std::string> paths;
    if (!buffer || !buffer[0]) return paths;

    const char* p = buffer;
    std::string first = p;
    p += first.size() + 1;
    if (!*p)
    {
        /**
         * @brief Handles push_back for this part of the project.
         * @param first The first value used by this operation.
         * @return The push_back value.
         */
        paths.push_back(first);
        return paths;
    }

    const std::string folder = first;
    while (*p)
    {
        std::string file = p;
        /**
         * @brief Handles push_back for this part of the project.
         * @return The push_back value.
         */
        paths.push_back(pathJoin(folder, file));
        p += file.size() + 1;
    }
    return paths;
}

/**
 * @brief Handles write grp file atomically for this part of the project.
 * @param path File path used by this operation.
 * @param entries The entries value used by this operation.
 * @param data Game data used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool writeGrpFileAtomically(const std::string& path, const std::vector<GrpMapEntry>& entries, const std::vector<std::vector<unsigned char> >& data)
{
    if (entries.size() != data.size() || entries.size() > 0xffffffffull) return false;

    const std::string tempPath = path + ".tmp";
    FILE* f = nullptr;
    if (fopen_s(&f, tempPath.c_str(), "wb") != 0 || !f) return false;

    bool ok = std::fwrite("KenSilverman", 1, 12, f) == 12;
    ok = ok && writeLe32(f, static_cast<long>(entries.size()));

    for (size_t i = 0; ok && i < entries.size(); ++i)
    {
        char rawName[12] = {};
        const size_t copy = std::min<size_t>(12, entries[i].name.size());
        if (copy > 0) std::memcpy(rawName, entries[i].name.data(), copy);
        ok = std::fwrite(rawName, 1, 12, f) == 12;
        ok = ok && writeLe32(f, static_cast<long>(data[i].size()));
    }

    for (size_t i = 0; ok && i < data.size(); ++i)
    {
        if (!data[i].empty())
            ok = std::fwrite(data[i].data(), 1, data[i].size(), f) == data[i].size();
    }

    std::fclose(f);
    if (!ok)
    {
        /**
         * @brief Handles delete file a for this part of the project.
         * @return The delete file a value.
         */
        DeleteFileA(tempPath.c_str());
        return false;
    }

    if (!MoveFileExA(tempPath.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    {
        /**
         * @brief Handles delete file a for this part of the project.
         * @return The delete file a value.
         */
        DeleteFileA(tempPath.c_str());
        return false;
    }
    return true;
}

/**
 * @brief Handles import files into grp for this part of the project.
 * @param paths The paths value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool importFilesIntoGrp(const std::vector<std::string>& paths)
{
    if (paths.empty()) return false;
    if (!ensureGrpEditorPath(true)) return false;

    char msg[512] = {};
    std::snprintf(msg, sizeof(msg), "Import %d file(s) into:\r\n%s\r\n\r\nThe GRP will be rewritten. Existing matching 12-character entry names will be replaced.",
        static_cast<int>(paths.size()), g.grpEditPath.c_str());
    if (MessageBoxA(g.main, msg, "GRP Import", MB_ICONQUESTION | MB_YESNO) != IDYES)
        return false;

    std::vector<GrpMapEntry> entries;
    if (!readGrpEntries(g.grpEditPath.c_str(), entries))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not read the GRP file before importing.", "GRP Import", MB_ICONERROR);
        return false;
    }

    /**
     * @brief Handles data for this part of the project.
     * @return The data value.
     */
    std::vector<std::vector<unsigned char> > data(entries.size());
    for (size_t i = 0; i < entries.size(); ++i)
    {
        if (!readGrpEntryBytes(g.grpEditPath.c_str(), entries[i], data[i]))
        {
            /**
             * @brief Handles message box a for this part of the project.
             * @param main The main value used by this operation.
             * @param MB_ICONERROR The mb_iconerror value used by this operation.
             * @return The message box a value.
             */
            MessageBoxA(g.main, "Could not read every current GRP entry. Import was canceled.", "GRP Import", MB_ICONERROR);
            return false;
        }
    }

    int imported = 0;
    for (const std::string& path : paths)
    {
        std::vector<unsigned char> bytes;
        if (!readFileBytesA(path, bytes)) continue;

        const std::string entryName = sanitizeGrpEntryName(path);
        const std::string key = upperAscii(entryName);
        int existing = -1;
        for (int i = 0; i < static_cast<int>(entries.size()); ++i)
        {
            if (upperAscii(entries[i].name) == key)
            {
                existing = i;
                break;
            }
        }

        if (existing >= 0)
        {
            data[existing] = bytes;
            entries[existing].size = static_cast<std::uint32_t>(bytes.size());
        }
        else
        {
            GrpMapEntry e;
            e.name = entryName;
            e.offset = 0;
            e.size = static_cast<std::uint32_t>(bytes.size());
            /**
             * @brief Handles push_back for this part of the project.
             * @param e The e value used by this operation.
             * @return The push_back value.
             */
            entries.push_back(e);
            /**
             * @brief Handles push_back for this part of the project.
             * @param bytes The bytes value used by this operation.
             * @return The push_back value.
             */
            data.push_back(bytes);
        }
        ++imported;
    }

    if (imported <= 0)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "None of the selected files could be imported.", "GRP Import", MB_ICONERROR);
        return false;
    }

    if (!writeGrpFileAtomically(g.grpEditPath, entries, data))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not rewrite the GRP file.", "GRP Import", MB_ICONERROR);
        return false;
    }

    /**
     * @brief Handles update grp edit panel for this part of the project.
     * @return The update grp edit panel value.
     */
    updateGrpEditPanel();
    /**
     * @brief Handles refresh tile list for this part of the project.
     * @return The refresh tile list value.
     */
    refreshTileList();
    /**
     * @brief Handles set status for this part of the project.
     * @param imported The imported value used by this operation.
     * @return The set status value.
     */
    setStatus("Imported %d file(s) into %s.", imported, pathBaseNameString(g.grpEditPath).c_str());
    return true;
}

/**
 * @brief Handles prompt import files into grp for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool promptImportFilesIntoGrp()
{
    if (!ensureGrpEditorPath(true)) return false;

    /**
     * @brief Handles file buffer for this part of the project.
     * @return The file buffer value.
     */
    std::vector<char> fileBuffer(32768, 0);
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "All files (*.*)\0*.*\0";
    ofn.lpstrFile = fileBuffer.data();
    ofn.nMaxFile = static_cast<DWORD>(fileBuffer.size());
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    if (!GetOpenFileNameA(&ofn)) return false;

    return importFilesIntoGrp(parseMultiSelectFileBuffer(fileBuffer.data()));
}

/**
 * @brief Handles layout grp edit controls for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void layoutGrpEditControls(HWND hwnd)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const int W = max(1, rc.right - rc.left);
    const int H = max(1, rc.bottom - rc.top);
    const int m = 14;
    int y = 12;

    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpPathLabel The grp path label value used by this operation.
     * @param m The m value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpPathLabel, m, y, W - 2 * m - 230, 22);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpSelectButton The grp select button value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpSelectButton, W - m - 220, y, 112, 25);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpRefreshButton The grp refresh button value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpRefreshButton, W - m - 104, y, 104, 25);
    y += 36;

    HWND exportLabel = GetDlgItem(hwnd, 1410);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param exportLabel The export label value used by this operation.
     * @param m The m value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(exportLabel, m, y + 4, 86, 20);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpExportPathEdit The grp export path edit value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpExportPathEdit, m + 92, y, max(120, W - (m + 92) - 126 - m), 24);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpChangeExportPathButton The grp change export path button value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpChangeExportPathButton, W - m - 118, y, 118, 25);
    y += 38;

    const int buttonsH = 40;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpList The grp list value used by this operation.
     * @param m The m value used by this operation.
     * @param y The y value used by this operation.
     * @param m The m value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpList, m, y, W - 2 * m, max(80, H - y - buttonsH - m));

    const int by = H - buttonsH + 6;
    const int buttonW = max(118, (W - 5 * m) / 4);
    int bx = m;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpExtractButton The grp extract button value used by this operation.
     * @param bx The bx value used by this operation.
     * @param by The by value used by this operation.
     * @param buttonW The button w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpExtractButton, bx, by, buttonW, 28); bx += buttonW + m;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpExtractAllButton The grp extract all button value used by this operation.
     * @param bx The bx value used by this operation.
     * @param by The by value used by this operation.
     * @param buttonW The button w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpExtractAllButton, bx, by, buttonW, 28); bx += buttonW + m;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param grpImportButton The grp import button value used by this operation.
     * @param bx The bx value used by this operation.
     * @param by The by value used by this operation.
     * @param buttonW The button w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.grpImportButton, bx, by, buttonW, 28);
}

/**
 * @brief Handles draw grp edit panel for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param hdc The hdc value used by this operation.
 */
static void drawGrpEditPanel(HWND hwnd, HDC hdc)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, rc, theme::WindowBg);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(hdc, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param MutedText The muted text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(hdc, theme::MutedText);
    HFONT oldFont = reinterpret_cast<HFONT>(SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT)));
    const char* note = "GRP Edit: select a GRP, choose an export folder, extract one/all entries, or import files into the archive.";
    /**
     * @brief Handles max for this part of the project.
     * @return The max value.
     */
    RECT textRc{ 14, max(0, rc.bottom - 20), max(15, rc.right - 14), max(1, rc.bottom - 4) };
    /**
     * @brief Draws text a using the supplied position and size.
     * @param hdc The hdc value used by this operation.
     * @param note The note value used by this operation.
     * @param textRc The text rc value used by this operation.
     * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(hdc, note, -1, &textRc, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldFont The old font value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldFont);
}

/**
 * @brief Handles grp edit proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The grp edit proc value.
 */
static LRESULT CALLBACK GrpEditProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
        g.grpPathLabel = makeTileArtControl(hwnd, "STATIC", "GRP: no file selected", SS_LEFT, 0, 1409);
        g.grpSelectButton = makeTileArtControl(hwnd, "BUTTON", "Select GRP...", BS_PUSHBUTTON, 0, ids::ID_GRP_SELECT_GRP);
        g.grpRefreshButton = makeTileArtControl(hwnd, "BUTTON", "Refresh", BS_PUSHBUTTON, 0, ids::ID_GRP_REFRESH);
        /**
         * @brief Handles make tile art control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make tile art control value.
         */
        makeTileArtControl(hwnd, "STATIC", "Export folder", SS_LEFT, 0, 1410);
        g.grpExportPathEdit = makeTileArtControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_GRP_EXPORT_PATH_EDIT);
        g.grpChangeExportPathButton = makeTileArtControl(hwnd, "BUTTON", "Change...", BS_PUSHBUTTON, 0, ids::ID_GRP_CHANGE_EXPORT_PATH);
        g.grpList = makeTileArtControl(hwnd, "LISTBOX", "", WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_EXTENDEDSEL, WS_EX_CLIENTEDGE, ids::ID_GRP_LIST);
        g.grpExtractButton = makeTileArtControl(hwnd, "BUTTON", "Extract selected...", BS_PUSHBUTTON, 0, ids::ID_GRP_EXTRACT_SELECTED);
        g.grpExtractAllButton = makeTileArtControl(hwnd, "BUTTON", "Extract all...", BS_PUSHBUTTON, 0, ids::ID_GRP_EXTRACT_ALL);
        g.grpImportButton = makeTileArtControl(hwnd, "BUTTON", "Import files...", BS_PUSHBUTTON, 0, ids::ID_GRP_IMPORT_FILES);
        /**
         * @brief Handles layout grp edit controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout grp edit controls value.
         */
        layoutGrpEditControls(hwnd);
        /**
         * @brief Handles update grp edit panel for this part of the project.
         * @return The update grp edit panel value.
         */
        updateGrpEditPanel();
        return 0;
    case WM_SIZE:
        /**
         * @brief Handles layout grp edit controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout grp edit controls value.
         */
        layoutGrpEditControls(hwnd);
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param TRUE The true value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ids::ID_GRP_SELECT_GRP:
            /**
             * @brief Handles prompt select grp for editor for this part of the project.
             * @return The prompt select grp for editor value.
             */
            promptSelectGrpForEditor();
            return 0;
        case ids::ID_GRP_CHANGE_EXPORT_PATH:
            /**
             * @brief Handles prompt grp export path for this part of the project.
             * @return The prompt grp export path value.
             */
            promptGrpExportPath("GRP export path");
            return 0;
        case ids::ID_GRP_EXTRACT_SELECTED:
            /**
             * @brief Handles extract grp entries to folder by indices for this part of the project.
             * @return The extract grp entries to folder by indices value.
             */
            extractGrpEntriesToFolderByIndices(selectedGrpEntryIndices());
            return 0;
        case ids::ID_GRP_EXTRACT_ALL:
            /**
             * @brief Handles extract all grp entries for this part of the project.
             * @return The extract all grp entries value.
             */
            extractAllGrpEntries();
            return 0;
        case ids::ID_GRP_IMPORT_FILES:
            /**
             * @brief Handles prompt import files into grp for this part of the project.
             * @return The prompt import files into grp value.
             */
            promptImportFilesIntoGrp();
            return 0;
        case ids::ID_GRP_REFRESH:
            /**
             * @brief Handles update grp edit panel for this part of the project.
             * @return The update grp edit panel value.
             */
            updateGrpEditPanel();
            return 0;
        case ids::ID_GRP_LIST:
            if (HIWORD(wp) == LBN_DBLCLK)
            {
                const int sel = g.grpList ? static_cast<int>(SendMessageA(g.grpList, LB_GETCURSEL, 0, 0)) : LB_ERR;
                /**
                 * @brief Handles extract grp entry to folder by index for this part of the project.
                 * @param sel The sel value used by this operation.
                 * @return The extract grp entry to folder by index value.
                 */
                extractGrpEntryToFolderByIndex(sel == LB_ERR ? -1 : sel);
                return 0;
            }
            break;
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw grp edit panel for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw grp edit panel value.
         */
        drawGrpEditPanel(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_DRAWITEM:
        /**
         * @brief Handles draw dark button for this part of the project.
         * @return The draw dark button value.
         */
        drawDarkButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles save art range to folder for this part of the project.
 * @param artIndex The art index value used by this operation.
 * @param folder The folder value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool saveArtRangeToFolder(int artIndex, const std::string& folder)
{
    const int start = artIndex * 256;
    const int end = min(MAXTILES - 1, start + 255);
    if (start < 0 || start >= MAXTILES || start > end) return false;

    char name[32];
    std::snprintf(name, sizeof(name), "TILES%03d.ART", artIndex);
    const std::string path = pathJoin(folder, name);

    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") != 0 || !f) return false;

    bool ok = true;
    ok = ok && writeLe32(f, 1);            // artversion
    ok = ok && writeLe32(f, MAXTILES);     // numtiles is historically unused, but Build writes a total count.
    ok = ok && writeLe32(f, start);
    ok = ok && writeLe32(f, end);

    for (int t = start; ok && t <= end; ++t) ok = writeLe16(f, tilesizx[t]);
    for (int t = start; ok && t <= end; ++t) ok = writeLe16(f, tilesizy[t]);
    for (int t = start; ok && t <= end; ++t) ok = writeLe32(f, picanm[t]);

    for (int t = start; ok && t <= end; ++t)
    {
        const int w = tilesizx[t];
        const int h = tilesizy[t];
        if (w <= 0 || h <= 0) continue;
        if (!waloff[t]) loadtile(static_cast<short>(t));
        const unsigned char* src = reinterpret_cast<const unsigned char*>(static_cast<std::intptr_t>(waloff[t]));
        if (!src) { ok = false; break; }
        const size_t bytes = static_cast<size_t>(w) * static_cast<size_t>(h);
        ok = std::fwrite(src, 1, bytes, f) == bytes;
    }

    std::fclose(f);
    if (!ok) DeleteFileA(path.c_str());
    return ok;
}

/**
 * @brief Handles save modified art files for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool saveModifiedArtFiles()
{
    if (!g.artDirty)
    {
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("No unsaved ART tile changes.");
        return true;
    }

    const std::string folder = artSaveFolder();
    if (folder.empty()) return false;

    std::set<int> artRanges;
    for (std::unordered_map<int, TileOverride>::const_iterator it = g.tileOverrides.begin(); it != g.tileOverrides.end(); ++it)
    {
        if (it->second.dirty) artRanges.insert(it->first / 256);
    }

    if (artRanges.empty())
    {
        /**
         * @brief Handles set art dirty for this part of the project.
         * @param false The false value used by this operation.
         * @return The set art dirty value.
         */
        setArtDirty(false);
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("No unsaved ART tile changes.");
        return true;
    }

    for (std::set<int>::const_iterator it = artRanges.begin(); it != artRanges.end(); ++it)
    {
        if (!saveArtRangeToFolder(*it, folder))
        {
            char msg[256];
            std::snprintf(msg, sizeof(msg), "Could not save TILES%03d.ART to the GRP folder.", *it);
            /**
             * @brief Handles message box a for this part of the project.
             * @param main The main value used by this operation.
             * @param msg The msg value used by this operation.
             * @param MB_ICONERROR The mb_iconerror value used by this operation.
             * @return The message box a value.
             */
            MessageBoxA(g.main, msg, "Save ART", MB_ICONERROR);
            return false;
        }
    }

    for (std::unordered_map<int, TileOverride>::iterator it = g.tileOverrides.begin(); it != g.tileOverrides.end(); ++it)
        it->second.dirty = false;

    /**
     * @brief Handles set art dirty for this part of the project.
     * @param false The false value used by this operation.
     * @return The set art dirty value.
     */
    setArtDirty(false);
    /**
     * @brief Handles update tile art panel for this part of the project.
     * @return The update tile art panel value.
     */
    updateTileArtPanel();
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Saved %d ART file(s) to %s.", static_cast<int>(artRanges.size()), folder.c_str());
    return true;
}

/**
 * @brief Handles layout tile art controls for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void layoutTileArtControls(HWND hwnd)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const int W = max(1, rc.right - rc.left);
    const int m = 14;
    const int top = 12;
    const int labelW = 56;
    const int editW = 90;
    int x = m;

    HWND tileLabel = GetDlgItem(hwnd, 1310);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param tileLabel The tile label value used by this operation.
     * @param x The x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(tileLabel, x, top + 4, labelW, 20);
    x += labelW;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artTileEdit The art tile edit value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @param editW The edit w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artTileEdit, x, top, editW, 24);
    x += editW + 8;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artUseSelectedButton The art use selected button value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artUseSelectedButton, x, top, 126, 25);
    x += 134;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artImportButton The art import button value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artImportButton, x, top, 104, 25);
    x += 112;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artExportButton The art export button value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artExportButton, x, top, 104, 25);
    x += 112;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artSaveButton The art save button value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artSaveButton, x, top, 112, 25);
    x += 120;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artPaletteButton The art palette button value used by this operation.
     * @param x The x value used by this operation.
     * @param top The top value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artPaletteButton, x, top, max(120, W - x - m), 25);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param artStatusLabel The art status label value used by this operation.
     * @param m The m value used by this operation.
     * @param m The m value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.artStatusLabel, m, top + 36, W - 2 * m, 22);
}

/**
 * @brief Handles draw tile art panel for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param hdc The hdc value used by this operation.
 */
static void drawTileArtPanel(HWND hwnd, HDC hdc)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, rc, theme::WindowBg);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(hdc, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param Text The text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(hdc, theme::Text);

    const int panelTop = 76;
    /**
     * @brief Handles max for this part of the project.
     * @return The max value.
     */
    RECT card{ 14, panelTop, max(15, rc.right - 14), max(panelTop + 240, rc.bottom - 14) };
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param card The card value used by this operation.
     * @param CardBg The card bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, card, theme::CardBg);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param card The card value used by this operation.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    drawRectFrame(hdc, card, theme::Border);

    const int previewSize = min(256, max(96, min(card.right - card.left - 36, card.bottom - card.top - 78)));
    const int px = card.left + 18;
    const int py = card.top + 46;

    HFONT oldFont = reinterpret_cast<HFONT>(SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT)));
    const char* title = "Tile Art Import / Export";
    /**
     * @brief Handles text out a for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param title The title value used by this operation.
     * @return The text out a value.
     */
    TextOutA(hdc, card.left + 18, card.top + 16, title, static_cast<int>(std::strlen(title)));

    /**
     * @brief Handles draw tile preview for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param selectedTile The selected tile value used by this operation.
     * @param px The px value used by this operation.
     * @param py The py value used by this operation.
     * @param previewSize The preview size value used by this operation.
     * @param previewSize The preview size value used by this operation.
     * @return The draw tile preview value.
     */
    drawTilePreview(hdc, g.selectedTile, px, py, previewSize, previewSize);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param previewFrame The preview frame value used by this operation.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    { RECT previewFrame{ px, py, px + previewSize, py + previewSize }; drawRectFrame(hdc, previewFrame, theme::Border); }

    char info[512];
    std::snprintf(info, sizeof(info),
        "Import PNG maps image colors to the Duke3D PALETTE.DAT palette and keeps transparent pixels as index 255.\r\n"
        "Save writes complete TILES###.ART replacement files beside DUKE3D.GRP, so the game can load them before the GRP.");
    RECT textRc{ px + previewSize + 24, py, card.right - 18, py + previewSize };
    /**
     * @brief Draws text a using the supplied position and size.
     * @param hdc The hdc value used by this operation.
     * @param info The info value used by this operation.
     * @param textRc The text rc value used by this operation.
     * @param DT_WORDBREAK The dt_wordbreak value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(hdc, info, -1, &textRc, DT_LEFT | DT_WORDBREAK);
    /**
     * @brief Selects the requested object.
     * @param hdc The hdc value used by this operation.
     * @param oldFont The old font value used by this operation.
     * @return The select object value.
     */
    SelectObject(hdc, oldFont);
}

/**
 * @brief Handles tile art proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The tile art proc value.
 */
static LRESULT CALLBACK TileArtProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
        /**
         * @brief Handles make tile art control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make tile art control value.
         */
        makeTileArtControl(hwnd, "STATIC", "Tile #", SS_LEFT, 0, 1310);
        g.artTileEdit = makeTileArtControl(hwnd, "EDIT", "0", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_ART_TILE_EDIT);
        g.artUseSelectedButton = makeTileArtControl(hwnd, "BUTTON", "Use selected tile", BS_PUSHBUTTON, 0, ids::ID_ART_USE_SELECTED);
        g.artImportButton = makeTileArtControl(hwnd, "BUTTON", "Import PNG...", BS_PUSHBUTTON, 0, ids::ID_ART_IMPORT_PNG);
        g.artExportButton = makeTileArtControl(hwnd, "BUTTON", "Export PNG...", BS_PUSHBUTTON, 0, ids::ID_ART_EXPORT_PNG);
        g.artSaveButton = makeTileArtControl(hwnd, "BUTTON", "Save ART files", BS_PUSHBUTTON, 0, ids::ID_ART_SAVE_ART);
        g.artPaletteButton = makeTileArtControl(hwnd, "BUTTON", "Reload palette from GRP", BS_PUSHBUTTON, 0, ids::ID_ART_RELOAD_GRP_PALETTE);
        g.artStatusLabel = makeTileArtControl(hwnd, "STATIC", "Tile art ready", SS_LEFT, 0, 1311);
        /**
         * @brief Handles layout tile art controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout tile art controls value.
         */
        layoutTileArtControls(hwnd);
        /**
         * @brief Handles update tile art panel for this part of the project.
         * @return The update tile art panel value.
         */
        updateTileArtPanel();
        return 0;
    case WM_SIZE:
        /**
         * @brief Handles layout tile art controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout tile art controls value.
         */
        layoutTileArtControls(hwnd);
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param TRUE The true value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ids::ID_ART_USE_SELECTED:
            /**
             * @brief Handles update tile art panel for this part of the project.
             * @return The update tile art panel value.
             */
            updateTileArtPanel();
            return 0;
        case ids::ID_ART_IMPORT_PNG:
            /**
             * @brief Handles import selected tile from png for this part of the project.
             * @return The import selected tile from png value.
             */
            importSelectedTileFromPng();
            return 0;
        case ids::ID_ART_EXPORT_PNG:
            /**
             * @brief Handles export selected tile to png for this part of the project.
             * @return The export selected tile to png value.
             */
            exportSelectedTileToPng();
            return 0;
        case ids::ID_ART_SAVE_ART:
            /**
             * @brief Handles save modified art files for this part of the project.
             * @return The save modified art files value.
             */
            saveModifiedArtFiles();
            return 0;
        case ids::ID_ART_RELOAD_GRP_PALETTE:
            if (ensureDukeGrpPath() && loadPaletteFromGrp(g.dukeGrpPath.c_str()))
            {
                /**
                 * @brief Handles set status for this part of the project.
                 * @return The set status value.
                 */
                setStatus("Reloaded Duke3D palette from %s.", pathBaseNameString(g.dukeGrpPath).c_str());
                /**
                 * @brief Handles refresh all views for this part of the project.
                 * @return The refresh all views value.
                 */
                refreshAllViews();
            }
            return 0;
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw tile art panel for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw tile art panel value.
         */
        drawTileArtPanel(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_DRAWITEM:
        /**
         * @brief Handles draw dark button for this part of the project.
         * @return The draw dark button value.
         */
        drawDarkButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}


// -----------------------------------------------------------------------------
// Right-side selection inspector.
// -----------------------------------------------------------------------------
/**
 * @brief Handles make inspector font for this part of the project.
 * @param points The points value used by this operation.
 * @param weight The weight value used by this operation.
 * @return The make inspector font value.
 */
static HFONT makeInspectorFont(int points, int weight)
{
    HDC hdc = GetDC(nullptr);
    const int dpiY = hdc ? GetDeviceCaps(hdc, LOGPIXELSY) : 96;
    if (hdc) ReleaseDC(nullptr, hdc);

    return CreateFontA(-MulDiv(points, dpiY, 72), 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, "Segoe UI");
}

/**
 * @brief Handles ensure inspector fonts for this part of the project.
 */
static void ensureInspectorFonts()
{
    if (!g.inspFont) g.inspFont = makeInspectorFont(9, FW_NORMAL);
    if (!g.inspBoldFont) g.inspBoldFont = makeInspectorFont(9, FW_SEMIBOLD);
}

/**
 * @brief Handles set control font for this part of the project.
 * @param h The h value used by this operation.
 * @param bold The bold value used by this operation.
 */
static void setControlFont(HWND h, bool bold = false)
{
    if (!h) return;
    /**
     * @brief Handles ensure inspector fonts for this part of the project.
     * @return The ensure inspector fonts value.
     */
    ensureInspectorFonts();
    /**
     * @brief Handles send message a for this part of the project.
     * @param h The h value used by this operation.
     * @param WM_SETFONT The wm_setfont value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The send message a value.
     */
    SendMessageA(h, WM_SETFONT, reinterpret_cast<WPARAM>(bold ? g.inspBoldFont : g.inspFont), TRUE);
}

/**
 * @brief Handles make inspector control for this part of the project.
 * @param parent The parent value used by this operation.
 * @param cls The cls value used by this operation.
 * @param text The text value used by this operation.
 * @param style The style value used by this operation.
 * @param exStyle The ex style value used by this operation.
 * @param id The id value used by this operation.
 * @param bold The bold value used by this operation.
 * @return The make inspector control value.
 */
static HWND makeInspectorControl(HWND parent, const char* cls, const char* text, DWORD style, DWORD exStyle, int id, bool bold = false)
{
    if (cls && std::strcmp(cls, "BUTTON") == 0) style |= BS_OWNERDRAW;
    // Static labels get transparent painting so the custom inspector cards show
    // through, closer to a modern C#/WinForms inspector instead of old group boxes.
    if (cls && std::strcmp(cls, "STATIC") == 0) exStyle |= WS_EX_TRANSPARENT;

    HWND h = CreateWindowExA(exStyle, cls, text ? text : "", WS_CHILD | WS_VISIBLE | style,
        0, 0, 10, 10, parent, reinterpret_cast<HMENU>(id), g.inst, nullptr);
    /**
     * @brief Handles set control font for this part of the project.
     * @param h The h value used by this operation.
     * @param bold The bold value used by this operation.
     * @return The set control font value.
     */
    setControlFont(h, bold);
    return h;
}

/**
 * @brief Handles move ctl for this part of the project.
 * @param h The h value used by this operation.
 * @param x The x value used by this operation.
 * @param y The y value used by this operation.
 * @param w The w value used by this operation.
 * @param ht The ht value used by this operation.
 */
static void moveCtl(HWND h, int x, int y, int w, int ht)
{
    if (h) MoveWindow(h, x, y, max(1, w), max(1, ht), TRUE);
}

/**
 * @brief Handles set edit long for this part of the project.
 * @param h The h value used by this operation.
 * @param value Value to set or check.
 */
static void setEditLong(HWND h, long value)
{
    if (!h) return;
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%ld", value);
    /**
     * @brief Sets the window text a to the value supplied by the caller.
     * @param h The h value used by this operation.
     * @param buf The buf value used by this operation.
     * @return The set window text a value.
     */
    SetWindowTextA(h, buf);
}

/**
 * @brief Handles set edit blank for this part of the project.
 * @param h The h value used by this operation.
 */
static void setEditBlank(HWND h)
{
    if (h) SetWindowTextA(h, "");
}

/**
 * @brief Handles read edit long for this part of the project.
 * @param h The h value used by this operation.
 * @param label The label value used by this operation.
 * @param out The out value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool readEditLong(HWND h, const char* label, long& out)
{
    char buf[128] = {};
    /**
     * @brief Returns the current window text a.
     * @param h The h value used by this operation.
     * @param buf The buf value used by this operation.
     * @return The get window text a value.
     */
    GetWindowTextA(h, buf, sizeof(buf));
    char* start = buf;
    while (*start == ' ' || *start == '\t') ++start;
    char* end = nullptr;
    long v = std::strtol(start, &end, 0);
    while (end && (*end == ' ' || *end == '\t')) ++end;
    if (!start[0] || !end || *end != 0)
    {
        char msg[192];
        std::snprintf(msg, sizeof(msg), "%s must be a valid number.", label ? label : "Value");
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param msg The msg value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, msg, "Selection properties", MB_ICONERROR);
        if (h) SetFocus(h);
        return false;
    }
    out = v;
    return true;
}

/**
 * @brief Handles enable ctl for this part of the project.
 * @param h The h value used by this operation.
 * @param enabled The enabled value used by this operation.
 */
static void enableCtl(HWND h, bool enabled)
{
    if (h) EnableWindow(h, enabled ? TRUE : FALSE);
}

/**
 * @brief Handles update inspector for this part of the project.
 */
static void updateInspector()
{
    if (!g.inspector || !g.inspTitle) return;

    g.inspectorUpdating = true;
    const bool surfaceOk = selectedSurfaceValid();
    const bool sectorOk = selectedSectorValid();
    const bool spriteOk = selectedSpriteValid();

    char title[160];
    if (surfaceOk)
    {
        if (g.sel.stat == SS_SPRITE)
            std::snprintf(title, sizeof(title), "Sprite %d  |  Sector %d", g.sel.wall, sprite[g.sel.wall].sectnum);
        /**
         * @brief Handles if for this part of the project.
         * @param stat The stat value used by this operation.
         * @return The if value.
         */
        else if (g.sel.stat == SS_WALL || g.sel.stat == SS_MASKED_WALL)
            std::snprintf(title, sizeof(title), "%s %d  |  Sector %d", selectedSurfaceName(), g.sel.wall, g.sel.sector);
        else
            std::snprintf(title, sizeof(title), "%s  |  Sector %d", selectedSurfaceName(), g.sel.sector);
    }
    /**
     * @brief Handles if for this part of the project.
     * @param sectorOk The sector ok value used by this operation.
     * @return The if value.
     */
    else if (sectorOk)
    {
        std::snprintf(title, sizeof(title), "Sector %d", g.sel.sector);
    }
    else
    {
        std::snprintf(title, sizeof(title), "Nothing selected");
    }
    /**
     * @brief Sets the window text a to the value supplied by the caller.
     * @param inspTitle The insp title value used by this operation.
     * @param title The title value used by this operation.
     * @return The set window text a value.
     */
    SetWindowTextA(g.inspTitle, title);

    if (g.inspSurfaceGroup) SetWindowTextA(g.inspSurfaceGroup, "Surface / Material");
    if (g.inspPositionGroup) SetWindowTextA(g.inspPositionGroup, "Sprite Position");
    if (g.inspSectorGroup) SetWindowTextA(g.inspSectorGroup, "Sector Data");

    /**
     * @brief Sets the window text a to the value supplied by the caller.
     * @param inspSurfaceTitle The insp surface title value used by this operation.
     * @param wall The wall value used by this operation.
     * @param floor The floor value used by this operation.
     * @param ceiling The ceiling value used by this operation.
     * @return The set window text a value.
     */
    SetWindowTextA(g.inspSurfaceTitle, surfaceOk ? selectedSurfaceName() : "Select a wall, floor, ceiling, or sprite");
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspTileEdit The insp tile edit value used by this operation.
     * @param surfaceOk The surface ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspTileEdit, surfaceOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspShadeEdit The insp shade edit value used by this operation.
     * @param surfaceOk The surface ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspShadeEdit, surfaceOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspPalEdit The insp pal edit value used by this operation.
     * @param surfaceOk The surface ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspPalEdit, surfaceOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspUseTileButton The insp use tile button value used by this operation.
     * @param surfaceOk The surface ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspUseTileButton, surfaceOk);

    if (surfaceOk)
    {
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspTileEdit The insp tile edit value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspTileEdit, getSelectedPic());
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspShadeEdit The insp shade edit value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspShadeEdit, getSelectedShadeValue());
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspPalEdit The insp pal edit value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspPalEdit, getSelectedPalValue());
    }
    else
    {
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspTileEdit The insp tile edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspTileEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspShadeEdit The insp shade edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspShadeEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspPalEdit The insp pal edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspPalEdit);
    }

    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspXEdit The insp x edit value used by this operation.
     * @param spriteOk The sprite ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspXEdit, spriteOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspYEdit The insp y edit value used by this operation.
     * @param spriteOk The sprite ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspYEdit, spriteOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspZEdit The insp z edit value used by this operation.
     * @param spriteOk The sprite ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspZEdit, spriteOk);
    if (spriteOk)
    {
        const spritetype& sp = sprite[g.sel.wall];
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspXEdit The insp x edit value used by this operation.
         * @param x The x value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspXEdit, sp.x);
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspYEdit The insp y edit value used by this operation.
         * @param y The y value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspYEdit, sp.y);
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspZEdit The insp z edit value used by this operation.
         * @param z The z value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspZEdit, sp.z);
    }
    else
    {
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspXEdit The insp x edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspXEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspYEdit The insp y edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspYEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspZEdit The insp z edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspZEdit);
    }

    char sectorTitle[128];
    if (sectorOk) std::snprintf(sectorTitle, sizeof(sectorTitle), "Sector %d", g.sel.sector);
    else std::snprintf(sectorTitle, sizeof(sectorTitle), "No sector selected");
    /**
     * @brief Sets the window text a to the value supplied by the caller.
     * @param inspSectorTitle The insp sector title value used by this operation.
     * @param sectorTitle The sector title value used by this operation.
     * @return The set window text a value.
     */
    SetWindowTextA(g.inspSectorTitle, sectorTitle);

    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspVisEdit The insp vis edit value used by this operation.
     * @param sectorOk The sector ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspVisEdit, sectorOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspLotagEdit The insp lotag edit value used by this operation.
     * @param sectorOk The sector ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspLotagEdit, sectorOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspHitagEdit The insp hitag edit value used by this operation.
     * @param sectorOk The sector ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspHitagEdit, sectorOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspApplyButton The insp apply button value used by this operation.
     * @param spriteOk The sprite ok value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspApplyButton, surfaceOk || sectorOk || spriteOk);
    /**
     * @brief Handles enable ctl for this part of the project.
     * @param inspRefreshButton The insp refresh button value used by this operation.
     * @param true The true value used by this operation.
     * @return The enable ctl value.
     */
    enableCtl(g.inspRefreshButton, true);

    if (sectorOk)
    {
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspVisEdit The insp vis edit value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspVisEdit, static_cast<unsigned char>(sector[g.sel.sector].visibility));
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspLotagEdit The insp lotag edit value used by this operation.
         * @param lotag The lotag value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspLotagEdit, sector[g.sel.sector].lotag);
        /**
         * @brief Handles set edit long for this part of the project.
         * @param inspHitagEdit The insp hitag edit value used by this operation.
         * @param hitag The hitag value used by this operation.
         * @return The set edit long value.
         */
        setEditLong(g.inspHitagEdit, sector[g.sel.sector].hitag);
    }
    else
    {
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspVisEdit The insp vis edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspVisEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspLotagEdit The insp lotag edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspLotagEdit);
        /**
         * @brief Handles set edit blank for this part of the project.
         * @param inspHitagEdit The insp hitag edit value used by this operation.
         * @return The set edit blank value.
         */
        setEditBlank(g.inspHitagEdit);
    }

    g.inspectorUpdating = false;
}

/**
 * @brief Handles apply inspector edits for this part of the project.
 * @param useCurrentTile The use current tile value used by this operation.
 */
static void applyInspectorEdits(bool useCurrentTile)
{
    if (g.inspectorUpdating) return;

    const bool surfaceOk = selectedSurfaceValid();
    const bool sectorOk = selectedSectorValid();
    const bool spriteOk = selectedSpriteValid();
    if (!surfaceOk && !sectorOk && !spriteOk)
    {
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("No selected wall/floor/ceiling/sprite/sector to edit.");
        return;
    }

    bool changed = false;
    if (surfaceOk)
    {
        long tileValue = g.selectedTile;
        if (!useCurrentTile && !readEditLong(g.inspTileEdit, "Texture", tileValue)) return;
        tileValue = clamp_long(tileValue, 0, MAXTILES - 1);
        changed = setSelectedPicDirect(static_cast<short>(tileValue)) || changed;
        if (useCurrentTile) setEditLong(g.inspTileEdit, tileValue);

        long shadeValue = 0;
        if (!readEditLong(g.inspShadeEdit, "Shade", shadeValue)) return;
        changed = setSelectedShadeDirect(static_cast<int>(shadeValue)) || changed;

        long palValue = 0;
        if (!readEditLong(g.inspPalEdit, "Palette", palValue)) return;
        changed = setSelectedPalDirect(static_cast<int>(palValue)) || changed;
    }

    // Sector fields are applied before sprite movement so moving a sprite into a
    // different sector does not accidentally copy the old sector tags/visibility
    // onto the new sector in the same Apply click.
    if (sectorOk)
    {
        sectortype& s = sector[g.sel.sector];
        long visValue = 0, loValue = 0, hiValue = 0;
        if (!readEditLong(g.inspVisEdit, "Sector visibility", visValue)) return;
        if (!readEditLong(g.inspLotagEdit, "Sector lotag", loValue)) return;
        if (!readEditLong(g.inspHitagEdit, "Sector hitag", hiValue)) return;

        const char vis = static_cast<char>(clamp_int(static_cast<int>(visValue), 0, 255));
        const short lotag = static_cast<short>(clamp_long(loValue, -32768, 65535));
        const short hitag = static_cast<short>(clamp_long(hiValue, -32768, 65535));

        if (s.visibility != vis) { s.visibility = vis; changed = true; }
        if (s.lotag != lotag) { s.lotag = lotag; changed = true; }
        if (s.hitag != hitag) { s.hitag = hitag; changed = true; }
    }

    if (spriteOk)
    {
        long xValue = 0, yValue = 0, zValue = 0;
        if (!readEditLong(g.inspXEdit, "Sprite X", xValue)) return;
        if (!readEditLong(g.inspYEdit, "Sprite Y", yValue)) return;
        if (!readEditLong(g.inspZEdit, "Sprite Z", zValue)) return;

        spritetype& sp = sprite[g.sel.wall];
        if (sp.x != xValue || sp.y != yValue || sp.z != zValue)
        {
            /**
             * @brief Handles setsprite for this part of the project.
             * @param wall The wall value used by this operation.
             * @param xValue The x value value used by this operation.
             * @param yValue The y value value used by this operation.
             * @param zValue The z value value used by this operation.
             * @return The setsprite value.
             */
            setsprite(g.sel.wall, xValue, yValue, zValue);
            g.sel.sector = sprite[g.sel.wall].sectnum;
            searchsector = g.sel.sector;
            searchwall = g.sel.wall;
            searchstat = static_cast<short>(g.sel.stat);
            changed = true;
        }
    }

    if (changed)
    {
        /**
         * @brief Handles set dirty for this part of the project.
         * @return The set dirty value.
         */
        setDirty();
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Selection properties updated.");
        /**
         * @brief Handles update inspector for this part of the project.
         * @return The update inspector value.
         */
        updateInspector();
        /**
         * @brief Handles refresh all views for this part of the project.
         * @return The refresh all views value.
         */
        refreshAllViews();
    }
    else
    {
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Selection properties unchanged.");
    }
}

/**
 * @brief Handles layout inspector controls for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void layoutInspectorControls(HWND hwnd)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    const int W = max(1, rc.right - rc.left);
    const int m = 10;
    const int cardX = m;
    const int cardW = max(1, W - 2 * m);
    const int cardPadX = 12;
    const int headerH = 26;
    const int contentX = cardX + cardPadX;
    const int contentW = max(1, cardW - 2 * cardPadX);
    const int labelW = clamp_int(contentW / 3, 58, 86);
    const int editGap = 8;
    const int editX = contentX + labelW + editGap;
    const int editW = max(56, cardX + cardW - cardPadX - editX);
    const int rowH = 23;
    int y = 10;

    HWND labelTexture = GetDlgItem(hwnd, 1201);
    HWND labelShade = GetDlgItem(hwnd, 1202);
    HWND labelPal = GetDlgItem(hwnd, 1203);
    HWND labelVis = GetDlgItem(hwnd, 1204);
    HWND labelLotag = GetDlgItem(hwnd, 1205);
    HWND labelHitag = GetDlgItem(hwnd, 1206);
    HWND labelX = GetDlgItem(hwnd, 1209);
    HWND labelY = GetDlgItem(hwnd, 1210);
    HWND labelZ = GetDlgItem(hwnd, 1211);

    const int selectionH = 70;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspSelectionGroup The insp selection group value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspSelectionGroup, contentX, y + 6, contentW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspTitle The insp title value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspTitle, contentX, y + headerH + 13, contentW, 22);
    y += selectionH + 10;

    const int surfaceH = 190;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspSurfaceGroup The insp surface group value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspSurfaceGroup, contentX, y + 6, contentW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspSurfaceTitle The insp surface title value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspSurfaceTitle, contentX, y + headerH + 9, contentW, 18);
    int rowY = y + headerH + 36;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelTexture The label texture value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelTexture, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspTileEdit The insp tile edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspTileEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspUseTileButton The insp use tile button value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspUseTileButton, contentX, rowY, contentW, 25); rowY += 35;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelShade The label shade value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelShade, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspShadeEdit The insp shade edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspShadeEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelPal The label pal value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelPal, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspPalEdit The insp pal edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspPalEdit, editX, rowY, editW, rowH);
    y += surfaceH + 10;

    const int positionH = 140;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspPositionGroup The insp position group value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspPositionGroup, contentX, y + 6, contentW, 18);
    rowY = y + headerH + 18;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelX The label x value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelX, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspXEdit The insp x edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspXEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelY The label y value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelY, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspYEdit The insp y edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspYEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelZ The label z value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelZ, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspZEdit The insp z edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspZEdit, editX, rowY, editW, rowH);
    y += positionH + 10;

    const int sectorH = 166;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspSectorGroup The insp sector group value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspSectorGroup, contentX, y + 6, contentW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspSectorTitle The insp sector title value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param contentW The content w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspSectorTitle, contentX, y + headerH + 9, contentW, 18);
    rowY = y + headerH + 36;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelVis The label vis value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelVis, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspVisEdit The insp vis edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspVisEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelLotag The label lotag value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelLotag, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspLotagEdit The insp lotag edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspLotagEdit, editX, rowY, editW, rowH); rowY += 31;
    /**
     * @brief Handles move ctl for this part of the project.
     * @param labelHitag The label hitag value used by this operation.
     * @param contentX The content x value used by this operation.
     * @param labelW The label w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(labelHitag, contentX, rowY + 4, labelW, 18);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspHitagEdit The insp hitag edit value used by this operation.
     * @param editX The edit x value used by this operation.
     * @param rowY The row y value used by this operation.
     * @param editW The edit w value used by this operation.
     * @param rowH The row h value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspHitagEdit, editX, rowY, editW, rowH);
    y += sectorH + 14;

    const int buttonW = max(92, (W - 3 * m) / 2);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspApplyButton The insp apply button value used by this operation.
     * @param m The m value used by this operation.
     * @param y The y value used by this operation.
     * @param buttonW The button w value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspApplyButton, m, y, buttonW, 30);
    /**
     * @brief Handles move ctl for this part of the project.
     * @param inspRefreshButton The insp refresh button value used by this operation.
     * @param m The m value used by this operation.
     * @param y The y value used by this operation.
     * @return The move ctl value.
     */
    moveCtl(g.inspRefreshButton, m + buttonW + m, y, W - (m + buttonW + 2 * m), 30);

    /**
     * @brief Handles invalidate rect for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The invalidate rect value.
     */
    InvalidateRect(hwnd, nullptr, TRUE);
}

/**
 * @brief Handles draw inspector card for this part of the project.
 * @param hdc The hdc value used by this operation.
 * @param r The r value used by this operation.
 */
static void drawInspectorCard(HDC hdc, const RECT& r)
{
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param r The r value used by this operation.
     * @param CardBg The card bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, r, theme::CardBg);

    RECT header = r;
    header.bottom = header.top + 26;
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param header The header value used by this operation.
     * @param HeaderBg The header bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, header, theme::HeaderBg);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param r The r value used by this operation.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    drawRectFrame(hdc, r, theme::Border);
}

/**
 * @brief Handles draw inspector chrome for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param hdc The hdc value used by this operation.
 */
static void drawInspectorChrome(HWND hwnd, HDC hdc)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, rc, theme::WindowBg);

    const int W = max(1, rc.right - rc.left);
    const int m = 10;
    const int cardX = m;
    const int cardW = max(1, W - 2 * m);
    int y = 10;

    const int heights[] = { 70, 190, 140, 166 };
    for (int i = 0; i < 4; ++i)
    {
        RECT card{ cardX, y, cardX + cardW, y + heights[i] };
        /**
         * @brief Handles draw inspector card for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param card The card value used by this operation.
         * @return The draw inspector card value.
         */
        drawInspectorCard(hdc, card);
        y += heights[i] + 10;
    }
}

/**
 * @brief Handles inspector proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The inspector proc value.
 */
static LRESULT CALLBACK InspectorProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
    {
        g.inspSelectionGroup = makeInspectorControl(hwnd, "STATIC", "Selection", SS_LEFT, 0, 1190, true);
        g.inspSurfaceGroup = makeInspectorControl(hwnd, "STATIC", "Surface / Material", SS_LEFT, 0, 1191, true);
        g.inspPositionGroup = makeInspectorControl(hwnd, "STATIC", "Sprite Position", SS_LEFT, 0, 1192, true);
        g.inspSectorGroup = makeInspectorControl(hwnd, "STATIC", "Sector Data", SS_LEFT, 0, 1193, true);

        g.inspTitle = makeInspectorControl(hwnd, "STATIC", "Nothing selected", SS_LEFT, 0, 1200, true);
        g.inspSurfaceTitle = makeInspectorControl(hwnd, "STATIC", "Select a surface", SS_LEFT, 0, 1207);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Texture", SS_LEFT, 0, 1201);
        g.inspTileEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_TILE_EDIT);
        g.inspUseTileButton = makeInspectorControl(hwnd, "BUTTON", "Use selected texture tile", BS_PUSHBUTTON, 0, ids::ID_INSP_USE_TILE);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Shade", SS_LEFT, 0, 1202);
        g.inspShadeEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_SHADE_EDIT);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Palette", SS_LEFT, 0, 1203);
        g.inspPalEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_PAL_EDIT);

        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "X", SS_LEFT, 0, 1209);
        g.inspXEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_X_EDIT);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Y", SS_LEFT, 0, 1210);
        g.inspYEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_Y_EDIT);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Z", SS_LEFT, 0, 1211);
        g.inspZEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_Z_EDIT);

        g.inspSectorTitle = makeInspectorControl(hwnd, "STATIC", "No sector selected", SS_LEFT, 0, 1208);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Visibility", SS_LEFT, 0, 1204);
        g.inspVisEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_VIS_EDIT);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Lotag", SS_LEFT, 0, 1205);
        g.inspLotagEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_LOTAG_EDIT);
        /**
         * @brief Handles make inspector control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param SS_LEFT The ss_left value used by this operation.
         * @return The make inspector control value.
         */
        makeInspectorControl(hwnd, "STATIC", "Hitag", SS_LEFT, 0, 1206);
        g.inspHitagEdit = makeInspectorControl(hwnd, "EDIT", "", ES_AUTOHSCROLL, WS_EX_CLIENTEDGE, ids::ID_INSP_HITAG_EDIT);

        g.inspApplyButton = makeInspectorControl(hwnd, "BUTTON", "Apply changes", BS_DEFPUSHBUTTON, 0, ids::ID_INSP_APPLY);
        g.inspRefreshButton = makeInspectorControl(hwnd, "BUTTON", "Revert", BS_PUSHBUTTON, 0, ids::ID_INSP_REFRESH);
        /**
         * @brief Handles layout inspector controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout inspector controls value.
         */
        layoutInspectorControls(hwnd);
        /**
         * @brief Handles update inspector for this part of the project.
         * @return The update inspector value.
         */
        updateInspector();
        return 0;
    }
    case WM_SIZE:
        /**
         * @brief Handles layout inspector controls for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout inspector controls value.
         */
        layoutInspectorControls(hwnd);
        return 0;
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case ids::ID_INSP_USE_TILE:
            /**
             * @brief Handles apply inspector edits for this part of the project.
             * @param true The true value used by this operation.
             * @return The apply inspector edits value.
             */
            applyInspectorEdits(true);
            return 0;
        case ids::ID_INSP_APPLY:
            /**
             * @brief Handles apply inspector edits for this part of the project.
             * @param false The false value used by this operation.
             * @return The apply inspector edits value.
             */
            applyInspectorEdits(false);
            return 0;
        case ids::ID_INSP_REFRESH:
            /**
             * @brief Handles update inspector for this part of the project.
             * @return The update inspector value.
             */
            updateInspector();
            return 0;
        }
        break;
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw inspector chrome for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw inspector chrome value.
         */
        drawInspectorChrome(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        HWND child = reinterpret_cast<HWND>(lp);
        const int id = GetDlgCtrlID(child);
        /**
         * @brief Sets the bk mode to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param TRANSPARENT The transparent value used by this operation.
         * @return The set bk mode value.
         */
        SetBkMode(hdc, TRANSPARENT);
        if (id >= 1190 && id <= 1193)
        {
            /**
             * @brief Sets the text color to the value supplied by the caller.
             * @param hdc The hdc value used by this operation.
             * @param Text The text value used by this operation.
             * @return The set text color value.
             */
            SetTextColor(hdc, theme::Text);
            return reinterpret_cast<LRESULT>(themeHeaderBrush());
        }
        if (id == 1200)
        {
            /**
             * @brief Sets the text color to the value supplied by the caller.
             * @param hdc The hdc value used by this operation.
             * @param Text The text value used by this operation.
             * @return The set text color value.
             */
            SetTextColor(hdc, theme::Text);
            return reinterpret_cast<LRESULT>(themeCardBrush());
        }
        if (id == 1207 || id == 1208)
        {
            /**
             * @brief Sets the text color to the value supplied by the caller.
             * @param hdc The hdc value used by this operation.
             * @param MutedText The muted text value used by this operation.
             * @return The set text color value.
             */
            SetTextColor(hdc, theme::MutedText);
            return reinterpret_cast<LRESULT>(themeCardBrush());
        }
        /**
         * @brief Sets the text color to the value supplied by the caller.
         * @param hdc The hdc value used by this operation.
         * @param MutedText The muted text value used by this operation.
         * @return The set text color value.
         */
        SetTextColor(hdc, theme::MutedText);
        return reinterpret_cast<LRESULT>(themeCardBrush());
    }
    case WM_CTLCOLOREDIT:
        return darkCtlColor(msg, wp);
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_DRAWITEM:
        /**
         * @brief Handles draw dark button for this part of the project.
         * @return The draw dark button value.
         */
        drawDarkButton(reinterpret_cast<DRAWITEMSTRUCT*>(lp));
        return TRUE;
    case WM_ERASEBKGND:
        return 1;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

// -----------------------------------------------------------------------------
// Main window layout and commands.
// -----------------------------------------------------------------------------
/**
 * @brief Handles switch tab for this part of the project.
 * @param tab The tab value used by this operation.
 */
static void switchTab(int tab)
{
    g.activeTab = clamp_int(tab, 0, 3);
    /**
     * @brief Handles tab ctrl_set cur sel for this part of the project.
     * @param tab The tab value used by this operation.
     * @param activeTab The active tab value used by this operation.
     * @return The tab ctrl_set cur sel value.
     */
    TabCtrl_SetCurSel(g.tab, g.activeTab);
    if (g.tab) RedrawWindow(g.tab, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
    /**
     * @brief Handles show window for this part of the project.
     * @param view2d The view2d value used by this operation.
     * @param activeTab The active tab value used by this operation.
     * @return The show window value.
     */
    ShowWindow(g.view2d, g.activeTab == 0 ? SW_SHOW : SW_HIDE);
    /**
     * @brief Handles show window for this part of the project.
     * @param host3d The host3d value used by this operation.
     * @param activeTab The active tab value used by this operation.
     * @return The show window value.
     */
    ShowWindow(g.host3d, g.activeTab == 1 ? SW_SHOW : SW_HIDE);
    /**
     * @brief Handles show window for this part of the project.
     * @param tileArt The tile art value used by this operation.
     * @param activeTab The active tab value used by this operation.
     * @return The show window value.
     */
    ShowWindow(g.tileArt, g.activeTab == 2 ? SW_SHOW : SW_HIDE);
    /**
     * @brief Handles show window for this part of the project.
     * @param grpEdit The grp edit value used by this operation.
     * @param activeTab The active tab value used by this operation.
     * @return The show window value.
     */
    ShowWindow(g.grpEdit, g.activeTab == 3 ? SW_SHOW : SW_HIDE);
    if (g.engine) ShowWindow(g.engine, g.activeTab == 1 ? SW_SHOW : SW_HIDE);
    if (g.activeTab == 1)
    {
        /**
         * @brief Handles attach engine window for this part of the project.
         * @return The attach engine window value.
         */
        attachEngineWindow();
        /**
         * @brief Sets the focus to the value supplied by the caller.
         * @param host3d The host3d value used by this operation.
         * @return The set focus value.
         */
        SetFocus(g.engine ? g.engine : g.host3d);
    }
    if (g.activeTab == 2) updateTileArtPanel();
    if (g.activeTab == 3) updateGrpEditPanel();
    /**
     * @brief Handles refresh all views for this part of the project.
     * @return The refresh all views value.
     */
    refreshAllViews();
}

/**
 * @brief Handles layout children for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void layoutChildren(HWND hwnd)
{
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    RECT rc{}; GetClientRect(hwnd, &rc);
    const int clientW = max(1, rc.right - rc.left);
    const int clientH = max(1, rc.bottom - rc.top);
    const int inspectorW = max(180, clientW / 5); // Right inspector: roughly 20% of the main window.
    const int editorW = max(1, clientW - inspectorW);

    const int texH = min(currentTextureBarHeight(), max(TEXTURE_BAR_MIN_HEIGHT, clientH - 120));
    const int tabH = max(0, clientH - texH);
    /**
     * @brief Handles move window for this part of the project.
     * @param tab The tab value used by this operation.
     * @param editorW The editor w value used by this operation.
     * @param tabH The tab h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.tab, 0, 0, editorW, tabH, TRUE);
    /**
     * @brief Handles move window for this part of the project.
     * @param textureBar The texture bar value used by this operation.
     * @param tabH The tab h value used by this operation.
     * @param editorW The editor w value used by this operation.
     * @param texH The tex h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.textureBar, 0, tabH, editorW, texH, TRUE);
    if (g.inspector) MoveWindow(g.inspector, editorW, 0, inspectorW, clientH, TRUE);

    /**
     * @brief Returns the current client rect.
     * @param tab The tab value used by this operation.
     * @param tr The tr value used by this operation.
     * @return The get client rect value.
     */
    RECT tr{}; GetClientRect(g.tab, &tr);
    /**
     * @brief Handles tab ctrl_adjust rect for this part of the project.
     * @param tab The tab value used by this operation.
     * @param FALSE The false value used by this operation.
     * @param tr The tr value used by this operation.
     * @return The tab ctrl_adjust rect value.
     */
    TabCtrl_AdjustRect(g.tab, FALSE, &tr);
    tr.left += TAB_MARGIN;
    tr.top += TAB_MARGIN;
    tr.right -= TAB_MARGIN;
    tr.bottom -= TAB_MARGIN;
    const int w = max(1, tr.right - tr.left);
    const int h = max(1, tr.bottom - tr.top);
    /**
     * @brief Handles move window for this part of the project.
     * @param view2d The view2d value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.view2d, tr.left, tr.top, w, h, TRUE);
    /**
     * @brief Handles move window for this part of the project.
     * @param host3d The host3d value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.host3d, tr.left, tr.top, w, h, TRUE);
    /**
     * @brief Handles move window for this part of the project.
     * @param tileArt The tile art value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.tileArt, tr.left, tr.top, w, h, TRUE);
    /**
     * @brief Handles move window for this part of the project.
     * @param grpEdit The grp edit value used by this operation.
     * @param left The left value used by this operation.
     * @param top The top value used by this operation.
     * @param w The w value used by this operation.
     * @param h The h value used by this operation.
     * @param TRUE The true value used by this operation.
     * @return The move window value.
     */
    MoveWindow(g.grpEdit, tr.left, tr.top, w, h, TRUE);
    if (g.engine)
        /**
         * @brief Sets the window pos to the value supplied by the caller.
         * @param engine Engine instance used by this example.
         * @param nullptr The nullptr value used by this operation.
         * @param w The w value used by this operation.
         * @param h The h value used by this operation.
         * @param SWP_SHOWWINDOW The swp_showwindow value used by this operation.
         * @return The set window pos value.
         */
        SetWindowPos(g.engine, nullptr, 0, 0, w, h, SWP_NOZORDER | SWP_SHOWWINDOW);
    if (g.tab)
        /**
         * @brief Handles redraw window for this part of the project.
         * @param tab The tab value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param RDW_FRAME The rdw_frame value used by this operation.
         * @return The redraw window value.
         */
        RedrawWindow(g.tab, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

/**
 * @brief Handles goto tile dialog for this part of the project.
 */
static void gotoTileDialog()
{
    long v = g.selectedTile;
    if (promptLong("Goto tile", "Tile number:", v, 0, MAXTILES - 1))
    {
        g.selectedTile = static_cast<short>(v);
        if (tilesizx[g.selectedTile] <= 0 || tilesizy[g.selectedTile] <= 0)
            /**
             * @brief Handles set status for this part of the project.
             * @param empty The empty value used by this operation.
             * @param selectedTile The selected tile value used by this operation.
             * @return The set status value.
             */
            setStatus("Tile %d is empty, but it is selected.", g.selectedTile);
        /**
         * @brief Handles center texture bar on selected for this part of the project.
         * @return The center texture bar on selected value.
         */
        centerTextureBarOnSelected();
    }
}

/**
 * @brief Handles show keyboard help for this part of the project.
 */
static void showKeyboardHelp()
{
    const char* msg =
        "2D view:\n"
        "  Right-click: context menu; right drag: pan; mouse wheel: zoom\n"
        "  Left drag vertex/sprite: move it\n"
        "  Space/click: begin/add sector points, Enter: close sector, Esc: cancel\n"
        "  Insert or right-click > Add point here: insert point on nearest wall; S: insert sprite; Delete: delete\n"
        "  G: grid size, L: grid lock, Ctrl+T: show tags\n"
        "  Shift-click a sprite/vertex overlap to grab the vertex instead of the sprite\n"
        "\n3D view:\n"
        "  W/A/S/D: move, arrows: look/turn, Space/C or PgUp/PgDn: fly up/down\n"
        "  Right drag: turn/look, left click: select wall/floor/sprite\n"
        "  Camera movement only runs while the 3D editor has focus\n"
        "  F2/F3/F4/F6: 2D, 3D, Tile Art, GRP Edit tabs; F5: run map in Duke3DX\n"
        "\nEditing:\n"
        "  Texture bar click: select tile, header button: expand/shrink browser\n"
        "  Tile Art tab: import/export PNG tiles and save TILES###.ART beside DUKE3D.GRP\n"
        "  GRP Edit tab: multi-select entries, extract selected/all, or import files into a GRP\n"
        "  Sprite selection: click a sprite, then edit X/Y/Z in the inspector\n"
        "  V/Ctrl-click: apply tile, Tab: copy properties, Enter: paste properties\n"
        "  B/1/M/T/P: blocking, one-way, masked, translucent, parallax\n"
        "  +/-: shade, PgUp/PgDn: adjust selected Z where applicable";
    /**
     * @brief Handles message box a for this part of the project.
     * @param main The main value used by this operation.
     * @param msg The msg value used by this operation.
     * @param MB_ICONINFORMATION The mb_iconinformation value used by this operation.
     * @return The message box a value.
     */
    MessageBoxA(g.main, msg, "Keyboard help", MB_ICONINFORMATION);
}

/**
 * @brief Handles mount group if exists for this part of the project.
 * @param name The name value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool mountGroupIfExists(const char* name)
{
    DWORD attr = GetFileAttributesA(name);
    if (attr == INVALID_FILE_ATTRIBUTES || (attr & FILE_ATTRIBUTE_DIRECTORY)) return false;
    const bool ok = initgroupfile(const_cast<char*>(name)) >= 0;
    if (ok && g.dukeGrpPath.empty())
    {
        g.dukeGrpPath = fullPathOf(name);
        if (g.grpEditPath.empty()) g.grpEditPath = g.dukeGrpPath;
        if (g.grpExportPath.empty()) g.grpExportPath = pathJoin(pathDirectory(g.grpEditPath), "grp_export");
    }
    return ok;
}

/**
 * @brief Handles load build assets for this part of the project.
 */
static void loadBuildAssets()
{
    /**
     * @brief Handles mount group if exists for this part of the project.
     * @return The mount group if exists value.
     */
    mountGroupIfExists("duke3d.grp");
    /**
     * @brief Handles mount group if exists for this part of the project.
     * @return The mount group if exists value.
     */
    mountGroupIfExists("DUKE3D.GRP");
    /**
     * @brief Handles initengine for this part of the project.
     * @return The initengine value.
     */
    initengine();
    /**
     * @brief Handles inittimerhandler for this part of the project.
     * @return The inittimerhandler value.
     */
    inittimerhandler();
    if (!g.dukeGrpPath.empty()) loadPaletteFromGrp(g.dukeGrpPath.c_str());
    /**
     * @brief Handles loadpics for this part of the project.
     * @return The loadpics value.
     */
    loadpics(const_cast<char*>("tiles000.art"));
    /**
     * @brief Handles refresh tile list for this part of the project.
     * @return The refresh tile list value.
     */
    refreshTileList();
}

/**
 * @brief Handles write map snapshot for run for this part of the project.
 * @param path File path used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool writeMapSnapshotForRun(const std::string& path)
{
    if (path.empty()) return false;
    short sect = g.startsect;
    /**
     * @brief Handles updatesector for this part of the project.
     * @param startx The startx value used by this operation.
     * @param starty The starty value used by this operation.
     * @param sect The sect value used by this operation.
     * @return The updatesector value.
     */
    updatesector(g.startx, g.starty, &sect);

    char filename[MAX_PATH] = {};
    std::strncpy(filename, path.c_str(), sizeof(filename) - 1);
    if (saveboard(filename, &g.startx, &g.starty, &g.startz, &g.startang, &sect) < 0)
        return false;
    g.startsect = sect;
    return true;
}

/**
 * @brief Handles module directory for this part of the project.
 * @return The module directory value.
 */
static std::string moduleDirectory()
{
    char path[MAX_PATH] = {};
    /**
     * @brief Returns the current module file name a.
     * @param nullptr The nullptr value used by this operation.
     * @param path File path used by this operation.
     * @return The get module file name a value.
     */
    GetModuleFileNameA(nullptr, path, sizeof(path));
    return pathDirectory(path);
}

/**
 * @brief Handles find duke3 dx for this part of the project.
 * @param exePath The exe path value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool findDuke3DX(std::string& exePath)
{
    std::vector<std::string> dirs;
    if (!g.dukeGrpPath.empty()) dirs.push_back(pathDirectory(g.dukeGrpPath));
    if (!g.boardGrpPath.empty()) dirs.push_back(pathDirectory(g.boardGrpPath));
    if (!g.boardPath.empty() && g.boardPath.find('(') == std::string::npos) dirs.push_back(pathDirectory(g.boardPath));
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    dirs.push_back(moduleDirectory());
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    dirs.push_back(".");

    for (size_t i = 0; i < dirs.size(); ++i)
    {
        const std::string candidate = pathJoin(dirs[i], "Duke3DX.exe");
        if (fileExistsA(candidate.c_str()))
        {
            exePath = fullPathOf(candidate.c_str());
            return true;
        }
    }

    char file[MAX_PATH] = "";
    OPENFILENAMEA ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = g.main;
    ofn.lpstrFilter = "Duke3DX executable (Duke3DX.exe)\0Duke3DX.exe\0Executables (*.exe)\0*.exe\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = sizeof(file);
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY;
    ofn.lpstrDefExt = "exe";
    if (!GetOpenFileNameA(&ofn)) return false;
    exePath = fullPathOf(file);
    return true;
}

/**
 * @brief Handles save before run if needed for this part of the project.
 * @return true when the operation succeeds; otherwise false.
 */
static bool saveBeforeRunIfNeeded()
{
    if (!g.dirty && !g.artDirty) return true;

    const int r = MessageBoxA(g.main,
        "The current map or tile art has unsaved changes.\r\n\r\nSave changes before running Duke3DX?",
        "Run map", MB_ICONQUESTION | MB_YESNO);
    if (r != IDYES)
    {
        /**
         * @brief Handles set status for this part of the project.
         * @return The set status value.
         */
        setStatus("Run canceled because changes were not saved.");
        return false;
    }

    bool ok = true;
    if (g.dirty)
    {
        if (g.boardFromGrp || g.boardPath.empty() || g.boardPath == "newboard.map")
            ok = promptSaveMap();
        else
            ok = saveMapFile(g.boardPath.c_str());
    }

    if (ok && g.artDirty)
        ok = saveModifiedArtFiles();

    if (!ok) setStatus("Run canceled because save failed or was canceled.");
    return ok;
}

/**
 * @brief Handles build run map path for this part of the project.
 * @param mapPath The map path value used by this operation.
 * @return true when the operation succeeds; otherwise false.
 */
static bool buildRunMapPath(std::string& mapPath)
{
    /**
     * @brief Handles clear for this part of the project.
     * @return The clear value.
     */
    mapPath.clear();

    if (!g.boardFromGrp && !g.boardPath.empty() && g.boardPath != "newboard.map")
    {
        if (g.dirty)
        {
            /**
             * @brief Handles message box a for this part of the project.
             * @param main The main value used by this operation.
             * @param MB_ICONWARNING The mb_iconwarning value used by this operation.
             * @return The message box a value.
             */
            MessageBoxA(g.main, "The map still has unsaved changes. Save it before running.", "Run map", MB_ICONWARNING);
            return false;
        }
        mapPath = fullPathOf(g.boardPath.c_str());
        return true;
    }

    std::string folder;
    if (!g.boardGrpPath.empty()) folder = pathDirectory(g.boardGrpPath);
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.dukeGrpPath.empty()) folder = pathDirectory(g.dukeGrpPath);
    else folder = moduleDirectory();

    std::string name;
    if (g.boardFromGrp && !g.boardGrpEntry.empty()) name = g.boardGrpEntry;
    /**
     * @brief Handles if for this part of the project.
     * @return The if value.
     */
    else if (!g.boardPath.empty() && g.boardPath != "newboard.map") name = pathBaseNameString(g.boardPath);
    else name = "BuildXRun.map";

    name = sanitizeFileName(forceMapExtension(name));
    mapPath = pathJoin(folder, name);
    if (!writeMapSnapshotForRun(mapPath))
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not write a temporary map file to run.", "Run map", MB_ICONERROR);
        return false;
    }
    return true;
}

/**
 * @brief Handles run current map for this part of the project.
 */
static void runCurrentMap()
{
    if (!saveBeforeRunIfNeeded()) return;

    std::string mapPath;
    if (!buildRunMapPath(mapPath)) return;

    std::string exePath;
    if (!findDuke3DX(exePath)) return;

    const std::string workDir = pathDirectory(exePath);
    std::string commandLine = "\"" + exePath + "\" /map \"" + mapPath + "\"";

    STARTUPINFOA si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    /**
     * @brief Handles mutable cmd for this part of the project.
     * @return The mutable cmd value.
     */
    std::vector<char> mutableCmd(commandLine.begin(), commandLine.end());
    /**
     * @brief Handles push_back for this part of the project.
     * @return The push_back value.
     */
    mutableCmd.push_back('\0');

    BOOL ok = CreateProcessA(exePath.c_str(), mutableCmd.data(), nullptr, nullptr, FALSE, 0, nullptr,
        /**
         * @brief Handles empty for this part of the project.
         * @return The empty value.
         */
        workDir.empty() ? nullptr : workDir.c_str(), &si, &pi);
    if (!ok)
    {
        /**
         * @brief Handles message box a for this part of the project.
         * @param main The main value used by this operation.
         * @param MB_ICONERROR The mb_iconerror value used by this operation.
         * @return The message box a value.
         */
        MessageBoxA(g.main, "Could not launch Duke3DX.exe.", "Run map", MB_ICONERROR);
        return;
    }

    /**
     * @brief Handles close handle for this part of the project.
     * @param hThread The h thread value used by this operation.
     * @return The close handle value.
     */
    CloseHandle(pi.hThread);
    /**
     * @brief Handles close handle for this part of the project.
     * @param hProcess The h process value used by this operation.
     * @return The close handle value.
     */
    CloseHandle(pi.hProcess);
    /**
     * @brief Handles set status for this part of the project.
     * @return The set status value.
     */
    setStatus("Launched Duke3DX.exe /map %s", pathBaseNameString(mapPath).c_str());
}


/**
 * @brief Handles handle command for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param id The id value used by this operation.
 */
static void handleCommand(HWND hwnd, int id)
{
    switch (id)
    {
    case ids::M_FILE_NEW:
        if (!confirmDiscardChanges()) break;
        /**
         * @brief Handles init new map for this part of the project.
         * @return The init new map value.
         */
        initNewMap();
        g.boardPath = "newboard.map";
        g.boardFromGrp = false;
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        g.boardGrpPath.clear();
        /**
         * @brief Handles clear for this part of the project.
         * @return The clear value.
         */
        g.boardGrpEntry.clear();
        /**
         * @brief Handles set dirty for this part of the project.
         * @param false The false value used by this operation.
         * @return The set dirty value.
         */
        setDirty(false);
        /**
         * @brief Handles update title for this part of the project.
         * @return The update title value.
         */
        updateTitle();
        /**
         * @brief Handles refresh all views for this part of the project.
         * @return The refresh all views value.
         */
        refreshAllViews();
        break;
    case ids::M_FILE_OPEN:
        if (confirmDiscardChanges()) promptOpenMap();
        break;
    case ids::M_FILE_OPEN_GRP:
        if (confirmDiscardChanges()) promptOpenMapFromGrp();
        break;
    case ids::M_FILE_SAVE:
    {
        bool ok = true;
        if (g.dirty)
        {
            if (g.boardFromGrp || g.boardPath.empty() || g.boardPath == "newboard.map") ok = promptSaveMap();
            else ok = saveMapFile(g.boardPath.c_str());
        }
        if (ok && g.artDirty) saveModifiedArtFiles();
        break;
    }
    case ids::M_FILE_SAVE_AS:
    {
        const bool ok = promptSaveMap();
        if (ok && g.artDirty) saveModifiedArtFiles();
        break;
    }
    case ids::M_FILE_RUN_MAP:
        /**
         * @brief Handles run current map for this part of the project.
         * @return The run current map value.
         */
        runCurrentMap();
        break;
    case ids::M_FILE_EXIT:
        /**
         * @brief Handles post message for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param WM_CLOSE The wm_close value used by this operation.
         * @return The post message value.
         */
        PostMessage(hwnd, WM_CLOSE, 0, 0);
        break;
    case ids::M_VIEW_2D:
        /**
         * @brief Handles switch tab for this part of the project.
         * @return The switch tab value.
         */
        switchTab(0); break;
    case ids::M_VIEW_3D:
        /**
         * @brief Handles switch tab for this part of the project.
         * @return The switch tab value.
         */
        switchTab(1); break;
    case ids::M_VIEW_TILE_ART:
        /**
         * @brief Handles switch tab for this part of the project.
         * @return The switch tab value.
         */
        switchTab(2); break;
    case ids::M_VIEW_GRPEDIT:
        /**
         * @brief Handles switch tab for this part of the project.
         * @return The switch tab value.
         */
        switchTab(3); break;
    case ids::M_VIEW_ZOOM_IN:
        g.zoom = min(g.zoom + (g.zoom >> 3) + 1, 65536); refreshAllViews(); break;
    case ids::M_VIEW_ZOOM_OUT:
        g.zoom = max(g.zoom - (g.zoom >> 3), 24); refreshAllViews(); break;
    case ids::M_VIEW_GRID:
        g.grid = (g.grid + 1) % 7; refreshAllViews(); break;
    case ids::M_VIEW_GRID_LOCK:
        g.gridLock = !g.gridLock; refreshAllViews(); break;
    case ids::M_VIEW_SHOW_TAGS:
        g.showTags = !g.showTags; refreshAllViews(); break;
    case ids::M_EDIT_BEGIN_DRAW:
        /**
         * @brief Handles begin or add draw point for this part of the project.
         * @param view2d The view2d value used by this operation.
         * @return The begin or add draw point value.
         */
        beginOrAddDrawPoint(g.view2d); break;
    case ids::M_EDIT_CLOSE_DRAW:
        /**
         * @brief Handles commit drawn sector for this part of the project.
         * @return The commit drawn sector value.
         */
        commitDrawnSector(); break;
    case ids::M_EDIT_CANCEL_DRAW:
        g.drawingSector = false; g.drawPts.clear(); refreshAllViews(); break;
    case ids::M_EDIT_INSERT_POINT:
        /**
         * @brief Handles insert point at mouse for this part of the project.
         * @param view2d The view2d value used by this operation.
         * @return The insert point at mouse value.
         */
        insertPointAtMouse(g.view2d); break;
    case ids::M_EDIT_INSERT_SPRITE:
        /**
         * @brief Handles insert sprite at for this part of the project.
         * @param x The x value used by this operation.
         * @param y The y value used by this operation.
         * @return The insert sprite at value.
         */
        insertSpriteAt(g.lastMapMouse.x, g.lastMapMouse.y); break;
    case ids::M_EDIT_DELETE:
        /**
         * @brief Handles delete selection for this part of the project.
         * @return The delete selection value.
         */
        deleteSelection(); break;
    case ids::M_EDIT_COPY_PROPS:
        /**
         * @brief Handles copy props for this part of the project.
         * @return The copy props value.
         */
        copyProps(); break;
    case ids::M_EDIT_PASTE_PROPS:
        /**
         * @brief Handles paste props for this part of the project.
         * @return The paste props value.
         */
        pasteProps(); break;
    case ids::M_EDIT_APPLY_TEXTURE:
        /**
         * @brief Handles apply selected texture for this part of the project.
         * @return The apply selected texture value.
         */
        applySelectedTexture(); break;
    case ids::M_EDIT_PROPERTIES:
        /**
         * @brief Handles edit properties for this part of the project.
         * @return The edit properties value.
         */
        editProperties(); break;
    case ids::M_TOOLS_RELINK:
        /**
         * @brief Handles rebuild sector links for this part of the project.
         * @return The rebuild sector links value.
         */
        rebuildSectorLinks(); setDirty(); refreshAllViews(); break;
    case ids::M_TOOLS_SET_START:
        g.startx = g.cam.x; g.starty = g.cam.y; g.startz = g.cam.z; g.startang = g.cam.ang; g.startsect = g.cam.sect; setDirty(); refreshAllViews(); break;
    case ids::M_TOOLS_TOGGLE_BLOCKING:
        /**
         * @brief Handles toggle blocking for this part of the project.
         * @return The toggle blocking value.
         */
        toggleBlocking(); break;
    case ids::M_TOOLS_TOGGLE_ONEWAY:
        /**
         * @brief Handles toggle one way for this part of the project.
         * @return The toggle one way value.
         */
        toggleOneWay(); break;
    case ids::M_TOOLS_TOGGLE_MASKED:
        /**
         * @brief Handles toggle masked for this part of the project.
         * @return The toggle masked value.
         */
        toggleMasked(); break;
    case ids::M_TOOLS_TOGGLE_TRANSLUCENT:
        /**
         * @brief Handles toggle translucent for this part of the project.
         * @return The toggle translucent value.
         */
        toggleTranslucent(); break;
    case ids::M_TOOLS_TOGGLE_PARALLAX:
        /**
         * @brief Handles toggle parallax for this part of the project.
         * @return The toggle parallax value.
         */
        toggleParallax(); break;
    case ids::M_TOOLS_SHADE_UP:
        /**
         * @brief Handles shade selection for this part of the project.
         * @return The shade selection value.
         */
        shadeSelection(+1); break;
    case ids::M_TOOLS_SHADE_DOWN:
        /**
         * @brief Handles shade selection for this part of the project.
         * @return The shade selection value.
         */
        shadeSelection(-1); break;
    case ids::M_TOOLS_Z_UP:
        /**
         * @brief Handles z adjust selection for this part of the project.
         * @return The z adjust selection value.
         */
        zAdjustSelection(-1024); break;
    case ids::M_TOOLS_Z_DOWN:
        /**
         * @brief Handles z adjust selection for this part of the project.
         * @return The z adjust selection value.
         */
        zAdjustSelection(+1024); break;
    case ids::M_TEXTURE_GOTO:
        /**
         * @brief Handles goto tile dialog for this part of the project.
         * @return The goto tile dialog value.
         */
        gotoTileDialog(); break;
    case ids::M_TEXTURE_TOGGLE_SIZE:
        /**
         * @brief Handles toggle texture bar size for this part of the project.
         * @return The toggle texture bar size value.
         */
        toggleTextureBarSize(); break;
    case ids::M_HELP_KEYS:
        /**
         * @brief Handles show keyboard help for this part of the project.
         * @return The show keyboard help value.
         */
        showKeyboardHelp(); break;
    }
}

/**
 * @brief Handles host3 d proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The host3 d proc value.
 */
static LRESULT CALLBACK Host3DProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
        return 1;
    case WM_SIZE:
        if (g.engine) SetWindowPos(g.engine, nullptr, 0, 0, LOWORD(lp), HIWORD(lp), SWP_NOZORDER | SWP_SHOWWINDOW);
        return 0;
    case WM_SETFOCUS:
        if (g.engine) SetFocus(g.engine);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles draw dark tab item for this part of the project.
 * @param dis The dis value used by this operation.
 */
static void drawDarkTabItem(const DRAWITEMSTRUCT* dis)
{
    if (!dis || !dis->hwndItem) return;

    RECT r = dis->rcItem;
    const bool selected = (dis->itemState & ODS_SELECTED) != 0 ||
        /**
         * @brief Handles tab ctrl_get cur sel for this part of the project.
         * @param hwndItem The hwnd item value used by this operation.
         * @return The tab ctrl_get cur sel value.
         */
        TabCtrl_GetCurSel(dis->hwndItem) == static_cast<int>(dis->itemID);

    /**
     * @brief Handles fill rect color for this part of the project.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(dis->hDC, r, selected ? theme::PanelBg : theme::WindowBg);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    drawRectFrame(dis->hDC, r, selected ? theme::Accent : theme::Border);

    char text[80] = {};
    TCITEMA item{};
    item.mask = TCIF_TEXT;
    item.pszText = text;
    item.cchTextMax = sizeof(text);
    /**
     * @brief Handles tab ctrl_get item for this part of the project.
     * @param item The item value used by this operation.
     * @return The tab ctrl_get item value.
     */
    TabCtrl_GetItem(dis->hwndItem, static_cast<int>(dis->itemID), &item);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(dis->hDC, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param MutedText The muted text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(dis->hDC, selected ? theme::Text : theme::MutedText);
    /**
     * @brief Handles inflate rect for this part of the project.
     * @param r The r value used by this operation.
     * @return The inflate rect value.
     */
    InflateRect(&r, -10, 0);
    /**
     * @brief Draws text a using the supplied position and size.
     * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(dis->hDC, text, -1, &r, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
}

/**
 * @brief Handles draw dark tab label for this part of the project.
 * @param tab The tab value used by this operation.
 * @param hdc The hdc value used by this operation.
 * @param index The index value used by this operation.
 * @param selected The selected value used by this operation.
 */
static void drawDarkTabLabel(HWND tab, HDC hdc, int index, bool selected)
{
    RECT r{};
    if (!TabCtrl_GetItemRect(tab, index, &r)) return;

    // Keep selected tabs visually connected to the dark pane and non-selected
    // tabs slightly recessed, matching the rest of the dark editor chrome.
    RECT fill = r;
    if (selected)
    {
        fill.top = max(0, fill.top - 1);
        fill.bottom += 2;
    }
    else
    {
        fill.top += 2;
    }

    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param fill The fill value used by this operation.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, fill, selected ? theme::PanelBg : theme::WindowBg);
    /**
     * @brief Handles draw rect frame for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param fill The fill value used by this operation.
     * @param Border The border value used by this operation.
     * @return The draw rect frame value.
     */
    drawRectFrame(hdc, fill, selected ? theme::Accent : theme::Border);

    if (selected)
    {
        // Cover the lower border of the active tab so it blends into the page.
        RECT seam = fill;
        seam.top = seam.bottom - 2;
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param seam The seam value used by this operation.
         * @param PanelBg The panel bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, seam, theme::PanelBg);
    }

    char text[96] = {};
    TCITEMA item{};
    item.mask = TCIF_TEXT;
    item.pszText = text;
    item.cchTextMax = sizeof(text);
    /**
     * @brief Handles tab ctrl_get item for this part of the project.
     * @param tab The tab value used by this operation.
     * @param index The index value used by this operation.
     * @param item The item value used by this operation.
     * @return The tab ctrl_get item value.
     */
    TabCtrl_GetItem(tab, index, &item);

    RECT textRc = r;
    /**
     * @brief Handles inflate rect for this part of the project.
     * @param textRc The text rc value used by this operation.
     * @return The inflate rect value.
     */
    InflateRect(&textRc, -12, 0);
    if (selected) textRc.top = max(0, textRc.top - 1);

    /**
     * @brief Sets the bk mode to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param TRANSPARENT The transparent value used by this operation.
     * @return The set bk mode value.
     */
    SetBkMode(hdc, TRANSPARENT);
    /**
     * @brief Sets the text color to the value supplied by the caller.
     * @param hdc The hdc value used by this operation.
     * @param MutedText The muted text value used by this operation.
     * @return The set text color value.
     */
    SetTextColor(hdc, selected ? theme::Text : theme::MutedText);
    HFONT oldFont = reinterpret_cast<HFONT>(SelectObject(hdc, GetStockObject(DEFAULT_GUI_FONT)));
    /**
     * @brief Draws text a using the supplied position and size.
     * @param hdc The hdc value used by this operation.
     * @param text The text value used by this operation.
     * @param textRc The text rc value used by this operation.
     * @param DT_END_ELLIPSIS The dt_end_ellipsis value used by this operation.
     * @return The draw text a value.
     */
    DrawTextA(hdc, text, -1, &textRc, DT_SINGLELINE | DT_CENTER | DT_VCENTER | DT_END_ELLIPSIS);
    if (oldFont) SelectObject(hdc, oldFont);
}

/**
 * @brief Handles draw dark tab control for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param hdc The hdc value used by this operation.
 */
static void drawDarkTabControl(HWND hwnd, HDC hdc)
{
    RECT rc{};
    /**
     * @brief Returns the current client rect.
     * @param hwnd The hwnd value used by this operation.
     * @param rc The rc value used by this operation.
     * @return The get client rect value.
     */
    GetClientRect(hwnd, &rc);
    /**
     * @brief Handles fill rect color for this part of the project.
     * @param hdc The hdc value used by this operation.
     * @param rc The rc value used by this operation.
     * @param WindowBg The window bg value used by this operation.
     * @return The fill rect color value.
     */
    fillRectColor(hdc, rc, theme::WindowBg);

    RECT pane = rc;
    /**
     * @brief Handles tab ctrl_adjust rect for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param FALSE The false value used by this operation.
     * @param pane The pane value used by this operation.
     * @return The tab ctrl_adjust rect value.
     */
    TabCtrl_AdjustRect(hwnd, FALSE, &pane);
    pane.left = max(rc.left, pane.left);
    pane.top = max(rc.top, pane.top);
    pane.right = min(rc.right, pane.right);
    pane.bottom = min(rc.bottom, pane.bottom);

    if (pane.right > pane.left && pane.bottom > pane.top)
    {
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param pane The pane value used by this operation.
         * @param PanelBg The panel bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, pane, theme::PanelBg);
        /**
         * @brief Handles draw rect frame for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param pane The pane value used by this operation.
         * @param Border The border value used by this operation.
         * @return The draw rect frame value.
         */
        drawRectFrame(hdc, pane, theme::Border);

        RECT inner = pane;
        /**
         * @brief Handles inflate rect for this part of the project.
         * @param inner The inner value used by this operation.
         * @return The inflate rect value.
         */
        InflateRect(&inner, -1, -1);
        if (inner.right > inner.left && inner.bottom > inner.top)
            /**
             * @brief Handles draw rect frame for this part of the project.
             * @param hdc The hdc value used by this operation.
             * @param inner The inner value used by this operation.
             * @return The draw rect frame value.
             */
            drawRectFrame(hdc, inner, RGB(38, 40, 46));
    }

    const int count = TabCtrl_GetItemCount(hwnd);
    const int selected = TabCtrl_GetCurSel(hwnd);

    for (int i = 0; i < count; ++i)
    {
        if (i != selected) drawDarkTabLabel(hwnd, hdc, i, false);
    }
    if (selected >= 0 && selected < count)
        /**
         * @brief Handles draw dark tab label for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @param selected The selected value used by this operation.
         * @param true The true value used by this operation.
         * @return The draw dark tab label value.
         */
        drawDarkTabLabel(hwnd, hdc, selected, true);
}

/**
 * @brief Handles dark tab proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The dark tab proc value.
 */
static LRESULT CALLBACK DarkTabProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        RECT rc{};
        /**
         * @brief Returns the current client rect.
         * @param hwnd The hwnd value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        GetClientRect(hwnd, &rc);
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param rc The rc value used by this operation.
         * @param WindowBg The window bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, rc, theme::WindowBg);
        return 1;
    }
    case WM_PAINT:
    {
        PAINTSTRUCT ps{};
        HDC hdc = BeginPaint(hwnd, &ps);
        /**
         * @brief Handles draw dark tab control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw dark tab control value.
         */
        drawDarkTabControl(hwnd, hdc);
        /**
         * @brief Finishes paint.
         * @param hwnd The hwnd value used by this operation.
         * @param ps The ps value used by this operation.
         * @return The end paint value.
         */
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_PRINTCLIENT:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        /**
         * @brief Handles draw dark tab control for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param hdc The hdc value used by this operation.
         * @return The draw dark tab control value.
         */
        drawDarkTabControl(hwnd, hdc);
        return 0;
    }
    case WM_THEMECHANGED:
    case WM_SETTINGCHANGE:
        /**
         * @brief Handles invalidate rect for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param TRUE The true value used by this operation.
         * @return The invalidate rect value.
         */
        InvalidateRect(hwnd, nullptr, TRUE);
        break;
    }

    if (g.oldTabProc)
        return CallWindowProcA(g.oldTabProc, hwnd, msg, wp, lp);
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles subclass dark tab control for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 */
static void subclassDarkTabControl(HWND hwnd)
{
    if (!hwnd || g.oldTabProc) return;

    // The normal themed tab control still paints a light page border even when
    // TCS_OWNERDRAWFIXED is used.  Subclass it so the whole tab frame and page
    // border are painted with our dark colors.
    g.oldTabProc = reinterpret_cast<WNDPROC>(SetWindowLongPtrA(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(DarkTabProc)));
    /**
     * @brief Handles redraw window for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param nullptr The nullptr value used by this operation.
     * @param RDW_FRAME The rdw_frame value used by this operation.
     * @return The redraw window value.
     */
    RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

/**
 * @brief Handles main proc for this part of the project.
 * @param hwnd The hwnd value used by this operation.
 * @param msg The msg value used by this operation.
 * @param wp The wp value used by this operation.
 * @param lp The lp value used by this operation.
 * @return The main proc value.
 */
static LRESULT CALLBACK MainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_ERASEBKGND:
    {
        HDC hdc = reinterpret_cast<HDC>(wp);
        RECT rc{};
        /**
         * @brief Returns the current client rect.
         * @param hwnd The hwnd value used by this operation.
         * @param rc The rc value used by this operation.
         * @return The get client rect value.
         */
        GetClientRect(hwnd, &rc);
        /**
         * @brief Handles fill rect color for this part of the project.
         * @param hdc The hdc value used by this operation.
         * @param rc The rc value used by this operation.
         * @param WindowBg The window bg value used by this operation.
         * @return The fill rect color value.
         */
        fillRectColor(hdc, rc, theme::WindowBg);
        return 1;
    }
    case WM_NCPAINT:
    {
        LRESULT result = DefWindowProcA(hwnd, msg, wp, lp);
        /**
         * @brief Handles paint dark window border for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The paint dark window border value.
         */
        paintDarkWindowBorder(hwnd);
        return result;
    }
    case WM_NCACTIVATE:
    {
        LRESULT result = DefWindowProcA(hwnd, msg, wp, lp);
        /**
         * @brief Handles enable dark title bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The enable dark title bar value.
         */
        enableDarkTitleBar(hwnd);
        /**
         * @brief Handles paint dark window border for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The paint dark window border value.
         */
        paintDarkWindowBorder(hwnd);
        return result;
    }
    case WM_ACTIVATE:
    case WM_THEMECHANGED:
    case WM_SETTINGCHANGE:
        /**
         * @brief Handles enable dark title bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The enable dark title bar value.
         */
        enableDarkTitleBar(hwnd);
        /**
         * @brief Handles paint dark window border for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The paint dark window border value.
         */
        paintDarkWindowBorder(hwnd);
        break;
    case WM_CREATE:
    {
        g.main = hwnd;
        /**
         * @brief Handles enable dark title bar for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The enable dark title bar value.
         */
        enableDarkTitleBar(hwnd);
        /**
         * @brief Sets the menu to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @return The set menu value.
         */
        SetMenu(hwnd, makeMainMenu());
        /**
         * @brief Draws menu bar using the supplied position and size.
         * @param hwnd The hwnd value used by this operation.
         * @return The draw menu bar value.
         */
        DrawMenuBar(hwnd);

        g.tab = CreateWindowExA(0, WC_TABCONTROLA, "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | TCS_OWNERDRAWFIXED,
            0, 0, 100, 100, hwnd, reinterpret_cast<HMENU>(ids::ID_TAB), g.inst, nullptr);
        TCITEMA item{};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<char*>("2D Editor");
        /**
         * @brief Handles tab ctrl_insert item for this part of the project.
         * @param tab The tab value used by this operation.
         * @param item The item value used by this operation.
         * @return The tab ctrl_insert item value.
         */
        TabCtrl_InsertItem(g.tab, 0, &item);
        item.pszText = const_cast<char*>("3D Editor");
        /**
         * @brief Handles tab ctrl_insert item for this part of the project.
         * @param tab The tab value used by this operation.
         * @param item The item value used by this operation.
         * @return The tab ctrl_insert item value.
         */
        TabCtrl_InsertItem(g.tab, 1, &item);
        item.pszText = const_cast<char*>("Tile Art");
        /**
         * @brief Handles tab ctrl_insert item for this part of the project.
         * @param tab The tab value used by this operation.
         * @param item The item value used by this operation.
         * @return The tab ctrl_insert item value.
         */
        TabCtrl_InsertItem(g.tab, 2, &item);
        item.pszText = const_cast<char*>("GRP Edit");
        /**
         * @brief Handles tab ctrl_insert item for this part of the project.
         * @param tab The tab value used by this operation.
         * @param item The item value used by this operation.
         * @return The tab ctrl_insert item value.
         */
        TabCtrl_InsertItem(g.tab, 3, &item);
        /**
         * @brief Handles subclass dark tab control for this part of the project.
         * @param tab The tab value used by this operation.
         * @return The subclass dark tab control value.
         */
        subclassDarkTabControl(g.tab);

        g.view2d = CreateWindowExA(0, "BuildEditor2DView", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_TABSTOP,
            0, 0, 100, 100, g.tab, reinterpret_cast<HMENU>(ids::ID_VIEW2D), g.inst, nullptr);
        g.host3d = CreateWindowExA(0, "BuildEditor3DHost", "", WS_CHILD | WS_CLIPSIBLINGS | WS_TABSTOP,
            0, 0, 100, 100, g.tab, reinterpret_cast<HMENU>(ids::ID_HOST3D), g.inst, nullptr);
        g.tileArt = CreateWindowExA(0, "BuildEditorTileArt", "", WS_CHILD | WS_CLIPSIBLINGS | WS_TABSTOP,
            0, 0, 100, 100, g.tab, reinterpret_cast<HMENU>(ids::ID_TILEART), g.inst, nullptr);
        g.grpEdit = CreateWindowExA(0, "BuildEditorGrpEdit", "", WS_CHILD | WS_CLIPSIBLINGS | WS_TABSTOP,
            0, 0, 100, 100, g.tab, reinterpret_cast<HMENU>(ids::ID_GRPEDIT), g.inst, nullptr);
        g.textureBar = CreateWindowExA(0, "BuildEditorTextureBar", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
            0, 0, 100, TEXTURE_BAR_HEIGHT, hwnd, reinterpret_cast<HMENU>(ids::ID_TEXTUREBAR), g.inst, nullptr);
        g.inspector = CreateWindowExA(0, "BuildEditorInspector", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
            0, 0, 100, 100, hwnd, reinterpret_cast<HMENU>(ids::ID_INSPECTOR), g.inst, nullptr);
        /**
         * @brief Handles update inspector for this part of the project.
         * @return The update inspector value.
         */
        updateInspector();
        /**
         * @brief Handles update tile art panel for this part of the project.
         * @return The update tile art panel value.
         */
        updateTileArtPanel();
        /**
         * @brief Handles update grp edit panel for this part of the project.
         * @return The update grp edit panel value.
         */
        updateGrpEditPanel();

        /**
         * @brief Handles query performance frequency for this part of the project.
         * @param freq The freq value used by this operation.
         * @return The query performance frequency value.
         */
        QueryPerformanceFrequency(&g.freq);
        /**
         * @brief Handles query performance counter for this part of the project.
         * @param lastTick The last tick value used by this operation.
         * @return The query performance counter value.
         */
        QueryPerformanceCounter(&g.lastTick);
        /**
         * @brief Sets the timer to the value supplied by the caller.
         * @param hwnd The hwnd value used by this operation.
         * @param TIMER_RENDER The timer_render value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The set timer value.
         */
        SetTimer(hwnd, ids::TIMER_RENDER, 16, nullptr);
        /**
         * @brief Handles update title for this part of the project.
         * @return The update title value.
         */
        updateTitle();
        /**
         * @brief Handles layout children for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout children value.
         */
        layoutChildren(hwnd);
        return 0;
    }
    case WM_SIZE:
        /**
         * @brief Handles layout children for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The layout children value.
         */
        layoutChildren(hwnd);
        return 0;
    case WM_MEASUREITEM:
    {
        MEASUREITEMSTRUCT* mis = reinterpret_cast<MEASUREITEMSTRUCT*>(lp);
        if (mis && mis->CtlType == ODT_MENU)
        {
            /**
             * @brief Handles measure dark menu item for this part of the project.
             * @param mis The mis value used by this operation.
             * @return The measure dark menu item value.
             */
            measureDarkMenuItem(mis);
            return TRUE;
        }
        break;
    }
    case WM_DRAWITEM:
    {
        DRAWITEMSTRUCT* dis = reinterpret_cast<DRAWITEMSTRUCT*>(lp);
        if (dis && dis->CtlType == ODT_MENU)
        {
            /**
             * @brief Handles draw dark menu item for this part of the project.
             * @param dis The dis value used by this operation.
             * @return The draw dark menu item value.
             */
            drawDarkMenuItem(dis);
            return TRUE;
        }
        if (dis && dis->CtlID == ids::ID_TAB)
        {
            /**
             * @brief Handles draw dark tab item for this part of the project.
             * @param dis The dis value used by this operation.
             * @return The draw dark tab item value.
             */
            drawDarkTabItem(dis);
            return TRUE;
        }
        break;
    }
    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
    case WM_CTLCOLORBTN:
        return darkCtlColor(msg, wp);
    case WM_NOTIFY:
        if (reinterpret_cast<NMHDR*>(lp)->hwndFrom == g.tab && reinterpret_cast<NMHDR*>(lp)->code == TCN_SELCHANGE)
            /**
             * @brief Handles switch tab for this part of the project.
             * @return The switch tab value.
             */
            switchTab(TabCtrl_GetCurSel(g.tab));
        return 0;
    case WM_TIMER:
        if (wp == ids::TIMER_RENDER) render3D();
        return 0;
    case WM_COMMAND:
        /**
         * @brief Handles handle command for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The handle command value.
         */
        handleCommand(hwnd, LOWORD(wp));
        return 0;
    case WM_KEYDOWN:
        if (GetKeyState(VK_CONTROL) & 0x8000)
        {
            if (wp == 'N') { handleCommand(hwnd, ids::M_FILE_NEW); return 0; }
            if (wp == 'O') { handleCommand(hwnd, ids::M_FILE_OPEN); return 0; }
            if (wp == 'S') { handleCommand(hwnd, ids::M_FILE_SAVE); return 0; }
            if (wp == 'T') { handleCommand(hwnd, ids::M_VIEW_SHOW_TAGS); return 0; }
        }
        if (wp == VK_F2) { switchTab(0); return 0; }
        if (wp == VK_F3) { switchTab(1); return 0; }
        if (wp == VK_F4) { switchTab(2); return 0; }
        if (wp == VK_F5) { runCurrentMap(); return 0; }
        if (wp == VK_F6) { switchTab(3); return 0; }
        break;
    case WM_CLOSE:
        if (!confirmDiscardChanges()) return 0;
        /**
         * @brief Handles destroy window for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @return The destroy window value.
         */
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        /**
         * @brief Handles kill timer for this part of the project.
         * @param hwnd The hwnd value used by this operation.
         * @param TIMER_RENDER The timer_render value used by this operation.
         * @return The kill timer value.
         */
        KillTimer(hwnd, ids::TIMER_RENDER);
        if (g.inspFont) { DeleteObject(g.inspFont); g.inspFont = nullptr; }
        if (g.inspBoldFont) { DeleteObject(g.inspBoldFont); g.inspBoldFont = nullptr; }
        /**
         * @brief Handles uninitengine for this part of the project.
         * @return The uninitengine value.
         */
        uninitengine();
        /**
         * @brief Handles uninitgroupfile for this part of the project.
         * @return The uninitgroupfile value.
         */
        uninitgroupfile();
        if (g.gdiplusToken)
        {
            Gdiplus::GdiplusShutdown(g.gdiplusToken);
            g.gdiplusToken = 0;
        }
        /**
         * @brief Handles release dark menu data for this part of the project.
         * @return The release dark menu data value.
         */
        releaseDarkMenuData();
        /**
         * @brief Handles release theme brushes for this part of the project.
         * @return The release theme brushes value.
         */
        releaseThemeBrushes();
        /**
         * @brief Handles post quit message for this part of the project.
         * @return The post quit message value.
         */
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wp, lp);
}

/**
 * @brief Handles register window classes for this part of the project.
 * @param inst The inst value used by this operation.
 */
static void registerWindowClasses(HINSTANCE inst)
{
    WNDCLASSA wc{};
    wc.hInstance = inst;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = themeWindowBrush();
    wc.style = CS_DBLCLKS;

    wc.lpfnWndProc = MainProc;
    wc.lpszClassName = "BuildWin32EditorMain";
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.lpfnWndProc = View2DProc;
    wc.lpszClassName = "BuildEditor2DView";
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.style = CS_DBLCLKS | CS_OWNDC;
    wc.lpfnWndProc = Host3DProc;
    wc.lpszClassName = "BuildEditor3DHost";
    wc.hbrBackground = reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = TileArtProc;
    wc.lpszClassName = "BuildEditorTileArt";
    wc.hbrBackground = themePanelBrush();
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = GrpEditProc;
    wc.lpszClassName = "BuildEditorGrpEdit";
    wc.hbrBackground = themePanelBrush();
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = TextureBarProc;
    wc.lpszClassName = "BuildEditorTextureBar";
    wc.hbrBackground = themePanelBrush();
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);

    wc.style = CS_DBLCLKS;
    wc.lpfnWndProc = InspectorProc;
    wc.lpszClassName = "BuildEditorInspector";
    wc.hbrBackground = themePanelBrush();
    wc.hIcon = nullptr;
    /**
     * @brief Handles register class a for this part of the project.
     * @param wc The wc value used by this operation.
     * @return The register class a value.
     */
    RegisterClassA(&wc);
}

/**
 * @brief Handles win main for this part of the project.
 * @param hInst The h inst value used by this operation.
 * @param HINSTANCE The hinstance value used by this operation.
 * @param lpCmdLine The lp cmd line value used by this operation.
 * @param nCmdShow The n cmd show value used by this operation.
 * @return The win main value.
 */
int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR lpCmdLine, int nCmdShow)
{
    g.inst = hInst;
    /**
     * @brief Handles enable process dark mode for this part of the project.
     * @return The enable process dark mode value.
     */
    enableProcessDarkMode();
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TAB_CLASSES | ICC_STANDARD_CLASSES;
    /**
     * @brief Handles init common controls ex for this part of the project.
     * @param icc The icc value used by this operation.
     * @return The init common controls ex value.
     */
    InitCommonControlsEx(&icc);

    Gdiplus::GdiplusStartupInput gdiplusInput;
    if (Gdiplus::GdiplusStartup(&g.gdiplusToken, &gdiplusInput, nullptr) != Gdiplus::Ok)
        g.gdiplusToken = 0;

    /**
     * @brief Handles register window classes for this part of the project.
     * @param hInst The h inst value used by this operation.
     * @return The register window classes value.
     */
    registerWindowClasses(hInst);
    /**
     * @brief Handles load build assets for this part of the project.
     * @return The load build assets value.
     */
    loadBuildAssets();

    int argc = 0;
    LPWSTR* argvW = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::string initialMap;
    if (argc >= 2 && argvW && argvW[1])
    {
        char mb[MAX_PATH] = {};
        /**
         * @brief Handles wide char to multi byte for this part of the project.
         * @param CP_ACP The cp_acp value used by this operation.
         * @param argvW The argv w value used by this operation.
         * @param mb The mb value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @param nullptr The nullptr value used by this operation.
         * @return The wide char to multi byte value.
         */
        WideCharToMultiByte(CP_ACP, 0, argvW[1], -1, mb, sizeof(mb), nullptr, nullptr);
        initialMap = mb;
    }
    if (argvW) LocalFree(argvW);

    bool initialLoaded = false;
    if (!initialMap.empty()) initialLoaded = loadMapFile(initialMap.c_str());
    /**
     * @brief Handles init new map for this part of the project.
     * @return The init new map value.
     */
    else initNewMap();

    HWND hwnd = CreateWindowExA(0, "BuildWin32EditorMain", "BuildX",
        WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
        CW_USEDEFAULT, CW_USEDEFAULT, 1280, 820,
        nullptr, nullptr, hInst, nullptr);
    if (!hwnd) return 1;

    g.main = hwnd;
    /**
     * @brief Handles enable dark title bar for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The enable dark title bar value.
     */
    enableDarkTitleBar(hwnd);
    /**
     * @brief Handles update title for this part of the project.
     * @return The update title value.
     */
    updateTitle();
    /**
     * @brief Handles show window for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @param SW_SHOWMAXIMIZED The sw_showmaximized value used by this operation.
     * @return The show window value.
     */
    ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    /**
     * @brief Handles enable dark title bar for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The enable dark title bar value.
     */
    enableDarkTitleBar(hwnd);
    /**
     * @brief Handles paint dark window border for this part of the project.
     * @param hwnd The hwnd value used by this operation.
     * @return The paint dark window border value.
     */
    paintDarkWindowBorder(hwnd);
    /**
     * @brief Draws menu bar using the supplied position and size.
     * @param hwnd The hwnd value used by this operation.
     * @return The draw menu bar value.
     */
    DrawMenuBar(hwnd);
    /**
     * @brief Updates window using the elapsed time.
     * @param hwnd The hwnd value used by this operation.
     * @return The update window value.
     */
    UpdateWindow(hwnd);

    if (!initialMap.empty() && initialLoaded)
        /**
         * @brief Handles update title for this part of the project.
         * @return The update title value.
         */
        updateTitle();

    MSG msg{};
    while (GetMessageA(&msg, nullptr, 0, 0) > 0)
    {
        if (msg.message == WM_KEYDOWN)
        {
            if (msg.wParam == VK_F2) { switchTab(0); continue; }
            if (msg.wParam == VK_F3) { switchTab(1); continue; }
            if (msg.wParam == VK_F4) { switchTab(2); continue; }
            if (msg.wParam == VK_F5) { runCurrentMap(); continue; }
            if (msg.wParam == VK_F6) { switchTab(3); continue; }
        }
        /**
         * @brief Handles translate message for this part of the project.
         * @param msg The msg value used by this operation.
         * @return The translate message value.
         */
        TranslateMessage(&msg);
        /**
         * @brief Handles dispatch message a for this part of the project.
         * @param msg The msg value used by this operation.
         * @return The dispatch message a value.
         */
        DispatchMessageA(&msg);
    }
    return static_cast<int>(msg.wParam);
}
