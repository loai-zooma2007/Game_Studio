#define NOMINMAX
#include <windows.h>
#include <array>
#include <memory>
#include <string>

#include "BoardGame_Framework.h"
#include "Dimond_Game.h"

namespace guiDiamond
{
    const int N = 7;
    const int CELL = 54;
    const int GAP = 4;
    const int LEFT = 20;
    const int TOP = 95;

    HWND g_cells[N][N];
    HWND g_statusText;
    HFONT g_bigFont;
    std::unique_ptr<bgf::GameEngine<char>> g_game;

    void UpdateScreen(HWND hwnd)
    {
        const auto board = g_game->get_board().get_display_matrix();
        bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

        for (int r = 0; r < N; ++r)
        {
            for (int c = 0; c < N; ++c)
            {
                char label[2] = {board[r][c], '\0'};
                SetWindowTextA(g_cells[r][c], label);
                EnableWindow(g_cells[r][c], !isOver);
            }
        }

        if (isOver)
        {
            std::string msg = g_game->get_status_message();
            SetWindowTextA(g_statusText, msg.c_str());
            MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
        }
        else
        {
            std::string turn = "Turn: " + g_game->get_current_player().get_name();
            SetWindowTextA(g_statusText, turn.c_str());
        }
    }

    void StartGame(HWND hwnd, bool vsAI)
    {
        auto board = std::make_shared<DiamondBoard>();
        auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

        std::shared_ptr<bgf::Player<char>> p2;
        if (vsAI)
            p2 = std::make_shared<DiamondMinimaxPlayer>("Smart AI", 'O');
        else
            p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);

        g_game = std::make_unique<bgf::GameEngine<char>>(
            board, std::array<std::shared_ptr<bgf::Player<char>>, 2>{p1, p2}, nullptr);
        UpdateScreen(hwnd);
    }

    LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
    {
        if (msg == WM_CREATE)
        {

            CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
                          20, 15, 190, 35, hwnd, (HMENU)1, nullptr, nullptr);
            CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
                          222, 15, 190, 35, hwnd, (HMENU)2, nullptr, nullptr);

            g_statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
                                         20, 60, 392, 25, hwnd, nullptr, nullptr, nullptr);

            // Large bold font for X and O
            g_bigFont = CreateFontA(30, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                    DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                    DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

            // 7x7 grid buttons (IDs 100 to 149)
            for (int r = 0; r < N; ++r)
            {
                for (int c = 0; c < N; ++c)
                {
                    if (!DiamondBoard::in_diamond(r, c))
                        continue;
                    int id = 100 + (r * N + c);
                    g_cells[r][c] = CreateWindowA("BUTTON", " ", WS_VISIBLE | WS_CHILD,
                                                  LEFT + c * (CELL + GAP), TOP + r * (CELL + GAP), CELL, CELL,
                                                  hwnd, (HMENU)(INT_PTR)id, nullptr, nullptr);
                    SendMessageA(g_cells[r][c], WM_SETFONT, (WPARAM)g_bigFont, TRUE);
                }
            }

            StartGame(hwnd, true); // Human vs AI by default
            return 0;
        }

        if (msg == WM_COMMAND)
        {
            int id = LOWORD(wParam);

            if (id == 1)
                StartGame(hwnd, true);
            if (id == 2)
                StartGame(hwnd, false);

            // Clicked one of the 25 board buttons
            if (id >= 100 && id < 100 + N * N)
            {
                int row = (id - 100) / N;
                int col = (id - 100) % N;
                char sym = g_game->get_current_player().get_symbol();

                // 1. Apply the human move through the framework
                if (g_game->submit_move(bgf::Move<char>(row, col, sym)))
                {
                    bool aiTurn = (g_game->get_status() == bgf::GameStatus::IN_PROGRESS) &&
                                  (g_game->get_current_player().get_type() != bgf::PlayerType::HUMAN);

                    if (aiTurn)
                    {
                        // Show the human move right away, then let the AI think
                        UpdateScreen(hwnd);
                        SetWindowTextA(g_statusText, "Smart AI is thinking...");
                        RedrawWindow(hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
                        g_game->step_ai();
                    }
                    UpdateScreen(hwnd);
                }
            }
            return 0;
        }

        if (msg == WM_DESTROY)
        {
            DeleteObject(g_bigFont);
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcA(hwnd, msg, wParam, lParam);
    }

    int run_gui(HINSTANCE hInstance, int nCmdShow)
    {
        WNDCLASSA wc = {};
        wc.lpfnWndProc = WindowProc;
        wc.hInstance = hInstance;
        wc.lpszClassName = "DiamondWindow";
        wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
        RegisterClassA(&wc);

        HWND hwnd = CreateWindowA("DiamondWindow", "Diamond X-O",
                                  WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 465, 575,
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
}
