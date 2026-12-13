#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "SUS_Game.h"

namespace guisus {

// UI Handles
HWND g_cells[3][3] = {};
HWND g_statusText;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

// Current score line, e.g. "S: 1   U: 0"
std::string ScoreText() {
    const auto* board = dynamic_cast<const SUSBoard*>(&g_game->get_board());
    if (!board) return "";
    return "S: " + std::to_string(board->get_score('S')) +
        "   U: " + std::to_string(board->get_score('U'));
}

// Update the buttons and the status bar from the engine's board
void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message() + "   (" + ScoreText() + ")";
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name() +
            "   (" + ScoreText() + ")";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// Start a new game (vsAI = true to play against Minimax)
void StartGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<SUSBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player S", 'S', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<SUSMinimaxPlayer>("Smart AI", 'U');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player U", 'U', bgf::PlayerType::HUMAN);

    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

// Window event handler
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        // Mode buttons
        CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 160, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            190, 15, 160, 35, hwnd, (HMENU)2, nullptr, nullptr);

        // Status bar
        g_statusText = CreateWindowA("STATIC", "Turn: Player S", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 330, 25, hwnd, nullptr, nullptr, nullptr);

        // Big font for S and U
        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = 100 + (r * 3 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 95 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) StartGame(hwnd, true);
        if (id == 2) StartGame(hwnd, false);

        // Click on one of the board cells
        if (id >= 100 && id <= 108) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;

            // Each player always places the same letter
            char sym = g_game->get_current_player().get_symbol();

            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        if (g_bigFont) DeleteObject(g_bigFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int run_gui(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "SUSWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("SUSWindow", "SUS",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 385, 470,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

} // namespace guisus
