// Nexo-Windows.cpp
// NEXO launcher: the single WinMain of the application.
// Opens each game's window from one main menu.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <iostream>

#include "Menu.h" // console menu (all games, including the console-only ones)

// Entry points of the separate game windows (defined in UI/*.cpp)
namespace gui4x4     { int run_gui(HINSTANCE hInstance, int nCmdShow); }
namespace guimemory  { int run_gui(HINSTANCE hInstance, int nCmdShow); }
namespace guipyramid { int run_gui(HINSTANCE hInstance, int nCmdShow); }

namespace guisus     { int run_gui(HINSTANCE hInstance, int nCmdShow); }
namespace guifourinrow { int run_gui(HINSTANCE hInstance, int nCmdShow); }

namespace {

enum ControlId : int {
    ID_4X4 = 101,
    ID_MEMORY,
    ID_PYRAMID,
    ID_SUS,
    ID_FOURINROW,
    ID_CONSOLE,
    ID_EXIT
};

HINSTANCE g_hInst = nullptr;
HFONT g_titleFont = nullptr;
HFONT g_buttonFont = nullptr;

// Hide the launcher, run a game window (it has its own message loop),
// then bring the launcher back when the game window is closed.
void RunGameWindow(HWND launcher, int (*run)(HINSTANCE, int)) {
    EnableWindow(launcher, FALSE);
    ShowWindow(launcher, SW_HIDE);

    run(g_hInst, SW_SHOWNORMAL);

    EnableWindow(launcher, TRUE);
    ShowWindow(launcher, SW_SHOW);
    SetForegroundWindow(launcher);
}

// The games that only exist as console games run in a console window.
void RunConsoleMenu(HWND launcher) {
    EnableWindow(launcher, FALSE);
    ShowWindow(launcher, SW_HIDE);

    if (AllocConsole()) {
        std::freopen("CONIN$", "r", stdin);
        std::freopen("CONOUT$", "w", stdout);
        std::freopen("CONOUT$", "w", stderr);
        std::cin.clear();
        std::cout.clear();

        display_menu();

        std::cout << "\nPress Enter to close this window...";
        std::cin.clear();
        std::cin.ignore(10000, '\n');
        std::cin.get();
        FreeConsole();
    }

    EnableWindow(launcher, TRUE);
    ShowWindow(launcher, SW_SHOW);
    SetForegroundWindow(launcher);
}

HWND AddButton(HWND parent, const char* text, int id, int y) {
    HWND b = CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        60, y, 280, 44, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        g_hInst, nullptr);
    SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(g_buttonFont), TRUE);
    return b;
}

LRESULT CALLBACK LauncherProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE: {
        g_titleFont = CreateFontA(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_buttonFont = CreateFontA(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        HWND title = CreateWindowA("STATIC", "NEXO", WS_VISIBLE | WS_CHILD | SS_CENTER,
            0, 20, 400, 56, hwnd, nullptr, g_hInst, nullptr);
        SendMessageA(title, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);

        AddButton(hwnd, "4x4 Tic-Tac-Toe", ID_4X4, 95);
        AddButton(hwnd, "Memory Tic-Tac-Toe", ID_MEMORY, 150);
        AddButton(hwnd, "Pyramid Tic-Tac-Toe", ID_PYRAMID, 205);
        AddButton(hwnd, "SUS", ID_SUS, 260);
        AddButton(hwnd, "Four-in-a-row", ID_FOURINROW, 315);
        AddButton(hwnd, "More games (console)", ID_CONSOLE, 370);
        AddButton(hwnd, "Exit", ID_EXIT, 440);
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case ID_4X4:     RunGameWindow(hwnd, gui4x4::run_gui); break;
        case ID_MEMORY:  RunGameWindow(hwnd, guimemory::run_gui); break;
        case ID_PYRAMID: RunGameWindow(hwnd, guipyramid::run_gui); break;
        case ID_SUS:       RunGameWindow(hwnd, guisus::run_gui); break;
        case ID_FOURINROW: RunGameWindow(hwnd, guifourinrow::run_gui); break;
        case ID_CONSOLE: RunConsoleMenu(hwnd); break;
        case ID_EXIT:    DestroyWindow(hwnd); break;
        }
        return 0;
    case WM_DESTROY:
        if (g_titleFont) DeleteObject(g_titleFont);
        if (g_buttonFont) DeleteObject(g_buttonFont);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    g_hInst = hInstance;

    WNDCLASSA wc = {};
    wc.lpfnWndProc = LauncherProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "NexoLauncher";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("NexoLauncher", "NEXO",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 550,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
