#define NOMINMAX
#include <windows.h>
#include <cctype>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Word_TicTacToe.h"

namespace guiword {

// UI Handles
HWND g_cells[3][3] = {};
HWND g_statusText;
HWND g_letterEdit;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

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
    EnableWindow(g_letterEdit, !isOver);

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name() +
            "  -  type a letter, then click a square";
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// Start a new game (vsAI = true to play against Minimax)
void StartGame(HWND hwnd, bool vsAI) {
    // The word list (Assets/text/dic.txt) is needed to know what a valid word is
    if (!WordBoard::dictionary_loaded()) {
        g_game.reset();
        MessageBoxA(hwnd, "Could not find Assets/text/dic.txt (the word list).\n"
            "Put the Assets folder next to the program and try again.",
            "Word Tic-Tac-Toe", MB_OK | MB_ICONERROR);
        return;
    }

    auto board = std::make_shared<WordBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player 1", '1', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<WordMinimaxPlayer>("Smart AI", '2');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player 2", '2', bgf::PlayerType::HUMAN);

    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    SetWindowTextA(g_letterEdit, "");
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

        // Letter box: the letter to place in the next move
        CreateWindowA("STATIC", "Letter:", WS_VISIBLE | WS_CHILD,
            120, 98, 55, 25, hwnd, nullptr, nullptr, nullptr);
        g_letterEdit = CreateWindowA("EDIT", "", WS_VISIBLE | WS_CHILD | WS_BORDER | ES_UPPERCASE | ES_CENTER,
            180, 94, 45, 28, hwnd, (HMENU)3, nullptr, nullptr);
        SendMessageA(g_letterEdit, EM_SETLIMITTEXT, 1, 0);

        // Big font for the letters
        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c) {
                int id = 100 + (r * 3 + c);
                g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                    20 + c * 105, 135 + r * 105, 100, 100,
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
        if (id >= 100 && id <= 108 && g_game) {
            int row = (id - 100) / 3;
            int col = (id - 100) % 3;

            // The player chooses the letter to place
            char text[4] = {};
            GetWindowTextA(g_letterEdit, text, sizeof(text));
            if (text[0] == '\0' || !std::isalpha(static_cast<unsigned char>(text[0]))) {
                SetWindowTextA(g_statusText, "Type a letter (A-Z) first, then click a square");
                SetFocus(g_letterEdit);
                return 0;
            }
            char letter = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));

            if (g_game->submit_move(bgf::Move<char>(row, col, letter))) {
                g_game->step_ai();
                SetWindowTextA(g_letterEdit, "");
                UpdateScreen(hwnd);
                SetFocus(g_letterEdit);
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
    wc.lpszClassName = "WordWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("WordWindow", "Word Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 385, 530,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

} // namespace guiword
