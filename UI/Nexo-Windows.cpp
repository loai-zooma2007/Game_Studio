// Nexo-Windows.cpp
// NEXO launcher: the single WinMain of the application.
// Opens each game's window from one main menu.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <iostream>

#include "Menu.h" // console menu (all games)

// Entry points of the separate game windows (defined in UI/*.cpp)
namespace gui5x5
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guiword
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace gui4x4
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guipyramid
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guinumerical
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guivanishing
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guimemory
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guisus
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guifourinrow
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guiMisere
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}
namespace guiDiamond
{
    int run_gui(HINSTANCE hInstance, int nCmdShow);
}

namespace
{

    // To add a game: declare its run_gui above and add one line here.
    struct GameEntry
    {
        const char *label;
        int (*run)(HINSTANCE, int);
    };

    const GameEntry kGames[] = {
        {"SUS", guisus::run_gui},
        {"Four-in-a-row", guifourinrow::run_gui},
        {"5x5 Tic-Tac-Toe", gui5x5::run_gui},
        {"Word Tic-Tac-Toe", guiword::run_gui},
        {"Misere Tic-Tac-Toe", guiMisere::run_gui},
        {"Diamond Tic-Tac-Toe", guiDiamond::run_gui},
        {"4x4 Tic-Tac-Toe", gui4x4::run_gui},
        {"Pyramid Tic-Tac-Toe", guipyramid::run_gui},
        {"Numerical Tic-Tac-Toe", guinumerical::run_gui},
        {"Vanishing Tic-Tac-Toe", guivanishing::run_gui},
        {"Memory Game", guimemory::run_gui},
    };
    constexpr int kGameCount = sizeof(kGames) / sizeof(kGames[0]);

    constexpr int ID_FIRST_GAME = 101; // game i has id ID_FIRST_GAME + i
    constexpr int ID_CONSOLE = 200;
    constexpr int ID_EXIT = 201;

    HINSTANCE g_hInst = nullptr;
    HFONT g_titleFont = nullptr;
    HFONT g_buttonFont = nullptr;

    // Hide the launcher, run a game window (it has its own message loop),
    // then bring the launcher back when the game window is closed.
    void RunGameWindow(HWND launcher, int (*run)(HINSTANCE, int))
    {
        EnableWindow(launcher, FALSE);
        ShowWindow(launcher, SW_HIDE);

        run(g_hInst, SW_SHOWNORMAL);

        EnableWindow(launcher, TRUE);
        ShowWindow(launcher, SW_SHOW);
        SetForegroundWindow(launcher);
    }

    // Console menu with every game
    void RunConsoleMenu(HWND launcher)
    {
        EnableWindow(launcher, FALSE);
        ShowWindow(launcher, SW_HIDE);

        if (AllocConsole())
        {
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

    HWND AddButton(HWND parent, const char *text, int id, int x, int y, int w)
    {
        HWND b = CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
                               x, y, w, 44, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                               g_hInst, nullptr);
        SendMessageA(b, WM_SETFONT, reinterpret_cast<WPARAM>(g_buttonFont), TRUE);
        return b;
    }

    LRESULT CALLBACK LauncherProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        switch (msg)
        {
        case WM_CREATE:
        {
            g_titleFont = CreateFontA(40, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
            g_buttonFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            HWND title = CreateWindowA("STATIC", "NEXO", WS_VISIBLE | WS_CHILD | SS_CENTER,
                                       0, 20, 400, 56, hwnd, nullptr, g_hInst, nullptr);
            SendMessageA(title, WM_SETFONT, reinterpret_cast<WPARAM>(g_titleFont), TRUE);

            // Two columns of buttons: all the games, then the console menu
            const int colX[2] = {25, 205};
            const int width = 165;
            int slot = 0;
            for (int i = 0; i < kGameCount; ++i, ++slot)
                AddButton(hwnd, kGames[i].label, ID_FIRST_GAME + i, colX[slot % 2], 90 + (slot / 2) * 52, width);
            AddButton(hwnd, "More games (console)", ID_CONSOLE, colX[slot % 2], 90 + (slot / 2) * 52, width);
            ++slot;

            AddButton(hwnd, "Exit", ID_EXIT, 25, 90 + ((slot + 1) / 2) * 52 + 10, 345);
            return 0;
        }
        case WM_COMMAND:
        {
            int id = LOWORD(wParam);
            if (id >= ID_FIRST_GAME && id < ID_FIRST_GAME + kGameCount)
                RunGameWindow(hwnd, kGames[id - ID_FIRST_GAME].run);
            else if (id == ID_CONSOLE)
                RunConsoleMenu(hwnd);
            else if (id == ID_EXIT)
                DestroyWindow(hwnd);
            return 0;
        }
        case WM_DESTROY:
            if (g_titleFont)
                DeleteObject(g_titleFont);
            if (g_buttonFont)
                DeleteObject(g_buttonFont);
            PostQuitMessage(0);
            return 0;
        }
        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

} // namespace

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow)
{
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
                              CW_USEDEFAULT, CW_USEDEFAULT, 400, 480,
                              nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}
