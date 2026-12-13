// 4x4-Windows.cpp
#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>

// Framework and game files
#include "BoardGame_Framework.h"
#include "4x4Tic-Tac-Toe.h"

namespace gui4x4 {

// UI Handles
HWND g_cells[4][4];
HWND g_statusText;
HWND g_hintText;
HFONT g_bigFont;
HFONT g_smallFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

// Selection state: (-1,-1) = nothing selected
int g_selectedRow = -1;
int g_selectedCol = -1;

// Update all 16 buttons + status + hint label from the framework's board
void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 4; ++c) {
            char cell = board[r][c];
            char label[8] = {0};

            bool isSelected = (r == g_selectedRow && c == g_selectedCol);
            if (isSelected) {
                // Highlight selected piece with brackets + smaller font so it fits
                label[0] = '['; label[1] = cell; label[2] = ']'; label[3] = '\0';
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_smallFont, TRUE);
            } else {
                label[0] = cell; label[1] = '\0';
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        SetWindowTextA(g_hintText, "");
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        char sym = g_game->get_current_player().get_symbol();
        std::string turn = "Turn: " + g_game->get_current_player().get_name()
            + " (" + std::string(1, sym) + ")";
        SetWindowTextA(g_statusText, turn.c_str());

        if (g_selectedRow >= 0) {
            std::string hint = "Selected (" + std::to_string(g_selectedRow) + ","
                + std::to_string(g_selectedCol)
                + ") - click an adjacent empty cell to move";
            SetWindowTextA(g_hintText, hint.c_str());
        }
        else {
            SetWindowTextA(g_hintText, "Click one of your pieces to select it");
        }
    }
}

// Start a new game (vsAI = true for Human vs Minimax, false for 2 Humans)
void StartGame(HWND hwnd, bool vsAI) {
    g_selectedRow = -1;
    g_selectedCol = -1;

    auto board = std::make_shared<fourXfourBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<fourXfourMinimaxPlayer>("Smart AI", 'O');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);

    // Pass nullptr for UI because Windows handles the screen
    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

// Handles all window events (creation, button clicks, closing)
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        // Mode buttons (ID 1 = vs AI, ID 2 = vs Human)
        CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 150, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            180, 15, 150, 35, hwnd, (HMENU)2, nullptr, nullptr);

        // Status label
        g_statusText = CreateWindowA("STATIC", "Turn: Player X",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 415, 25, hwnd, nullptr, nullptr, nullptr);

        // Hint label (tells player what to do)
        g_hintText = CreateWindowA("STATIC", "Click one of your pieces to select it",
            WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 85, 415, 20, hwnd, nullptr, nullptr, nullptr);

        // Large bold font for X/O
        g_bigFont = CreateFontA(48, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // Smaller font for selected piece  ->  "[X]" needs to fit
        g_smallFont = CreateFontA(28, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // 4x4 Grid buttons (IDs 100 to 115)
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                int id = 100 + (r * 4 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 115 + r * 105, 100, 100,
                    hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
            }
        }

        StartGame(hwnd, true); // Start Human vs AI by default
        return 0;
    }

    if (msg == WM_COMMAND) {
        int id = LOWORD(wParam);

        if (id == 1) { StartGame(hwnd, true);  return 0; }
        if (id == 2) { StartGame(hwnd, false); return 0; }

        // Clicked one of the 16 board buttons
        if (id >= 100 && id <= 115) {
            if (g_game->get_status() != bgf::GameStatus::IN_PROGRESS) return 0;
            if (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN) return 0;

            int r = (id - 100) / 4;
            int c = (id - 100) % 4;
            char sym = g_game->get_current_player().get_symbol();
            char cellSym = g_game->get_board().get_cell(r, c);

            if (g_selectedRow == -1) {
                // Nothing selected yet -> try to select
                if (cellSym == sym) {
                    g_selectedRow = r;
                    g_selectedCol = c;
                    UpdateScreen(hwnd);
                }
            }
            else {
                if (r == g_selectedRow && c == g_selectedCol) {
                    // Clicked same piece -> deselect
                    g_selectedRow = -1;
                    g_selectedCol = -1;
                    UpdateScreen(hwnd);
                }
                else if (cellSym == sym) {
                    // Clicked another of my own pieces -> change selection
                    g_selectedRow = r;
                    g_selectedCol = c;
                    UpdateScreen(hwnd);
                }
                else if (cellSym == ' ') {
                    // Empty cell -> try to move if orthogonally adjacent
                    int dx = (r > g_selectedRow) ? (r - g_selectedRow) : (g_selectedRow - r);
                    int dy = (c > g_selectedCol) ? (c - g_selectedCol) : (g_selectedCol - c);
                    if (dx + dy == 1) {
                        bgf::Move<char> move(r, c, sym, g_selectedRow, g_selectedCol);
                        if (g_game->submit_move(move)) {
                            g_selectedRow = -1;
                            g_selectedCol = -1;

                            // If next player is AI, let the framework run its turn
                            g_game->step_ai();
                            UpdateScreen(hwnd);
                        }
                    }
                }
            }
            return 0;
        }
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcA(hwnd, msg, wParam, lParam);
}

int run_gui(HINSTANCE hInstance, int nCmdShow) {
    WNDCLASSA wc = {};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "FourXFourWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("FourXFourWindow", "4x4 Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 490, 640,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

} // namespace gui4x4
