#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Numerical_Game.h"

namespace guinumerical {

// UI Handles
HWND g_cells[3][3] = {};
HWND g_numbers[10] = {}; // g_numbers[1..9]
HWND g_statusText;
HFONT g_bigFont;
HFONT g_smallFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;
int g_selected = 0; // number chosen for the next move (0 = none)

// Update the buttons and the status bar from the engine's board
void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);
    char current = g_game->get_current_player().get_symbol(); // 'O' = odd numbers, 'E' = even

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    // Number buttons: only unused numbers of the current player's kind
    const auto* numBoard = dynamic_cast<const NumericalBoard*>(&g_game->get_board());
    for (int n = 1; n <= 9; ++n) {
        bool used = numBoard && numBoard->is_number_used(n);
        bool mine = ((n % 2 != 0) == (current == 'O'));
        EnableWindow(g_numbers[n], !isOver && !used && mine);
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name();
        if (g_selected > 0) turn += "  -  number " + std::to_string(g_selected) + ", click a square";
        else turn += "  -  pick a number below";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// Start a new game (vsAI = true to play against Minimax)
void StartGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<NumericalBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player 1 (Odd)", 'O', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<NumericalMinimaxPlayer>("Smart AI (Even)", 'E');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player 2 (Even)", 'E', bgf::PlayerType::HUMAN);

    g_selected = 0;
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
        g_statusText = CreateWindowA("STATIC", "", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 330, 25, hwnd, nullptr, nullptr, nullptr);

        // Fonts
        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        g_smallFont = CreateFontA(22, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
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

        // Number buttons 1..9
        for (int n = 1; n <= 9; ++n) {
            char text[2] = { (char)('0' + n), '\0' };
            g_numbers[n] = CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD,
                20 + (n - 1) * 37, 420, 34, 38,
                hwnd, (HMENU)(INT_PTR)(200 + n), nullptr, nullptr);
            SendMessageA(g_numbers[n], WM_SETFONT, (WPARAM)g_smallFont, TRUE);
        }

        StartGame(hwnd, true);
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) StartGame(hwnd, true);
        if (id == 2) StartGame(hwnd, false);

        // Choose a number
        if (id >= 201 && id <= 209) {
            g_selected = id - 200;
            UpdateScreen(hwnd);
        }

        // Click on one of the board cells
        if (id >= 100 && id <= 108) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;

            if (g_selected == 0) {
                SetWindowTextA(g_statusText, "Pick a number below first");
                return 0;
            }

            if (g_game->submit_move(bgf::Move<char>(row, col, (char)('0' + g_selected)))) {
                g_selected = 0;
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
            else {
                SetWindowTextA(g_statusText, "That square is taken - choose another");
            }
        }
        return 0;
    }

    if (msg == WM_DESTROY) {
        if (g_bigFont) DeleteObject(g_bigFont);
        if (g_smallFont) DeleteObject(g_smallFont);
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int run_gui(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "NumericalWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("NumericalWindow", "Numerical Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 385, 520,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

} // namespace guinumerical
