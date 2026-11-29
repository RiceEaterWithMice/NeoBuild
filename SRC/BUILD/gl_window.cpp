//
// BUILD/gl_window.cpp
// Split out of the original BUILD.CPP: gl_window responsibilities.
//

#include "../build_common.h"
#include "../build_internal.h"

namespace buildgl
{
LRESULT CALLBACK Engine_KeyboardWndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
    {
        switch (msg)
        {
        case WM_KEYDOWN:
        case WM_SYSKEYDOWN:
        case WM_KEYUP:
        case WM_SYSKEYUP:
        case WM_CHAR:
        case WM_ACTIVATEAPP:
        case WM_KILLFOCUS:
            return Engine_KeyboardWndProc(hwnd, msg, wp, lp);

        case WM_CLOSE: g.quit = true; DestroyWindow(hwnd); return 0;
        case WM_DESTROY: g.quit = true; PostQuitMessage(0); return 0;
        case WM_SIZE:
            syncClientSize(LOWORD(lp), HIWORD(lp), true);
            return 0;
        default: return DefWindowProc(hwnd, msg, wp, lp);
        }
    }

    static bool createWindow(int width, int height, const char* title)
    {
        if (g.ready)
        {
            if (g.hwnd)
            {
                DWORD style = static_cast<DWORD>(GetWindowLongA(g.hwnd, GWL_STYLE));
                RECT wr{ 0, 0, width, height };
                AdjustWindowRect(&wr, style, FALSE);
                SetWindowPos(g.hwnd, nullptr, 0, 0, wr.right - wr.left, wr.bottom - wr.top, SWP_NOMOVE | SWP_NOZORDER);

                RECT cr{};
                GetClientRect(g.hwnd, &cr);
                syncClientSize(cr.right - cr.left, cr.bottom - cr.top, true);
            }
            else
            {
                syncClientSize(width, height, true);
            }
            return true;
        }

        HINSTANCE inst = GetModuleHandle(nullptr);
        WNDCLASSA wc{};
        wc.style = CS_OWNDC | CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = wndProc;
        wc.hInstance = inst;
        wc.lpszClassName = "BuildGL1DropInWindow";
        wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
        RegisterClassA(&wc);

        DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
        RECT rc{ 0, 0, width, height };
        AdjustWindowRect(&rc, style, FALSE);

        g.hwnd = CreateWindowA(wc.lpszClassName, title ? title : "Duke Nukem 3D",
            style, CW_USEDEFAULT, CW_USEDEFAULT,
            rc.right - rc.left, rc.bottom - rc.top,
            nullptr, nullptr, inst, nullptr);
        if (!g.hwnd) return false;

        g.hdc = GetDC(g.hwnd);
        PIXELFORMATDESCRIPTOR pfd{};
        pfd.nSize = sizeof(pfd);
        pfd.nVersion = 1;
        pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
        pfd.iPixelType = PFD_TYPE_RGBA;
        pfd.cColorBits = 32;
        pfd.cDepthBits = 24;
        pfd.cAlphaBits = 8;
        pfd.iLayerType = PFD_MAIN_PLANE;
        int pf = ChoosePixelFormat(g.hdc, &pfd);
        if (pf <= 0 || !SetPixelFormat(g.hdc, pf, &pfd)) return false;

        g.hglrc = wglCreateContext(g.hdc);
        if (!g.hglrc || !wglMakeCurrent(g.hdc, g.hglrc)) return false;

        g.ready = true;
        RECT cr{};
        GetClientRect(g.hwnd, &cr);
        syncClientSize(cr.right - cr.left, cr.bottom - cr.top, true);

        glEnable(GL_TEXTURE_2D);
        glEnable(GL_DEPTH_TEST);
        glDepthFunc(GL_LEQUAL);
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.05f);
        glDisable(GL_CULL_FACE);
        glClearDepth(1.0);
        glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
        return true;
    }

    static void destroy()
    {
        if (g.hglrc)
        {
            wglMakeCurrent(nullptr, nullptr);
            wglDeleteContext(g.hglrc);
            g.hglrc = nullptr;
        }
        if (g.hwnd && g.hdc)
        {
            ReleaseDC(g.hwnd, g.hdc);
            g.hdc = nullptr;
        }
        if (g.hwnd)
        {
            DestroyWindow(g.hwnd);
            g.hwnd = nullptr;
        }
        g.ready = false;
    }

    static void pump()
    {
        MSG msg;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
    }

} // namespace buildgl
