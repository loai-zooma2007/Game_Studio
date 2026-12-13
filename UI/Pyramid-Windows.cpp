#define NOMINMAX
#include <windows.h>
#include <memory>
#include <string>
#include <array>

#include "BoardGame_Framework.h"
#include "Pyramid_TicTacToe.h"

namespace guipyramid {

// UI Handles - نستخدم 3x5 لكن بعض الخلايا لن تُنشأ (فهي جدران)
HWND g_cells[3][5] = {};
HWND g_statusText;
HFONT g_bigFont;
std::unique_ptr<bgf::GameEngine<char>> g_game;

// تحديد الخلايا القابلة للعب (شكل الهرم)
bool IsPlayable(int r, int c) {
    if (r == 0) return c == 2;                 // قمة الهرم
    if (r == 1) return c >= 1 && c <= 3;       // الصف الأوسط
    if (r == 2) return c >= 0 && c <= 4;       // القاعدة
    return false;
}

// تحديث الأزرار وشريط الحالة من لوحة الإطار
void UpdateScreen(HWND hwnd) {
    const auto board = g_game->get_board().get_display_matrix();
    bool isOver = (g_game->get_status() != bgf::GameStatus::IN_PROGRESS);

    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 5; ++c) {
            if (!g_cells[r][c]) continue;      // خلية جدار - لم تُنشأ
            char label[2] = { board[r][c], '\0' };
            SetWindowTextA(g_cells[r][c], label);
            EnableWindow(g_cells[r][c], !isOver);
        }
    }

    if (isOver) {
        std::string msg = g_game->get_status_message();
        SetWindowTextA(g_statusText, msg.c_str());
        MessageBoxA(hwnd, msg.c_str(), "Game Over", MB_OK);
    }
    else {
        std::string turn = "Turn: " + g_game->get_current_player().get_name();
        SetWindowTextA(g_statusText, turn.c_str());
    }
}

// بدء لعبة جديدة (vsAI = true للعب ضد Minimax)
void StartGame(HWND hwnd, bool vsAI) {
    auto board = std::make_shared<PyramidBoard>();
    auto p1 = std::make_shared<bgf::Player<char>>("Player X", 'X', bgf::PlayerType::HUMAN);

    std::shared_ptr<bgf::Player<char>> p2;
    if (vsAI)
        p2 = std::make_shared<PyramidMinimaxPlayer>("Smart AI", 'O');
    else
        p2 = std::make_shared<bgf::Player<char>>("Player O", 'O', bgf::PlayerType::HUMAN);

    g_game = std::make_unique<bgf::GameEngine<char>>(board, std::array{ p1, p2 }, nullptr);
    UpdateScreen(hwnd);
}

// معالج أحداث النافذة
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CREATE) {
        // أزرار اختيار الوضع
        CreateWindowA("BUTTON", "New: Human vs AI", WS_VISIBLE | WS_CHILD,
            20, 15, 160, 35, hwnd, (HMENU)1, nullptr, nullptr);
        CreateWindowA("BUTTON", "New: 2 Players", WS_VISIBLE | WS_CHILD,
            190, 15, 160, 35, hwnd, (HMENU)2, nullptr, nullptr);

        // شريط الحالة
        g_statusText = CreateWindowA("STATIC", "Turn: Player X", WS_VISIBLE | WS_CHILD | SS_CENTER,
            20, 60, 535, 25, hwnd, nullptr, nullptr, nullptr);

        // خط كبير لعرض X و O
        g_bigFont = CreateFontA(56, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            DEFAULT_QUALITY, DEFAULT_PITCH | FF_SWISS, "Segoe UI");

        // إنشاء أزرار الخلايا القابلة للعب فقط (شكل الهرم)
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (!IsPlayable(r, c)) continue;
                int id = 100 + (r * 5 + c);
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

        // نقرة على إحدى خلايا اللوحة
        if (id >= 100 && id <= 114) {
            int row = (id - 100) / 5;
            int col = (id - 100) % 5;

            if (!IsPlayable(row, col)) return 0;

            char sym = g_game->get_current_player().get_symbol();

            if (g_game->submit_move(bgf::Move<char>(row, col, sym))) {
                g_game->step_ai();
                UpdateScreen(hwnd);
            }
        }
        return 0;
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
    wc.lpszClassName = "PyramidWindow";
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    RegisterClassA(&wc);

    HWND hwnd = CreateWindowA("PyramidWindow", "Pyramid Tic-Tac-Toe",
        WS_OVERLAPPEDWINDOW & ~WS_THICKFRAME & ~WS_MAXIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, 590, 470,
        nullptr, nullptr, hInstance, nullptr);

    ShowWindow(hwnd, nCmdShow);

    MSG msg;
    while (GetMessageA(&msg, nullptr, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return 0;
}

} // namespace guipyramid
