#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

#include "Word_TicTacToe.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

namespace
{
    constexpr int INF = 1000000;

    // ---------- dictionary: a 26x26x26 lookup table filled from dic.txt ----------

    vector<string> dictionary_paths()
    {
        const char *relative[] = {"Assets/text/dic.txt", "../Assets/text/dic.txt",
                                  "../../Assets/text/dic.txt", "../../../Assets/text/dic.txt",
                                  "dic.txt"};
        vector<string> paths;
#ifdef _WIN32
        // Next to the executable, wherever the program was started from.
        char buffer[MAX_PATH];
        DWORD n = GetModuleFileNameA(nullptr, buffer, MAX_PATH);
        if (n > 0 && n < MAX_PATH)
        {
            string dir(buffer, n);
            size_t slash = dir.find_last_of("\\/");
            if (slash != string::npos)
            {
                dir.resize(slash + 1);
                for (const char *r : relative)
                    paths.push_back(dir + r);
            }
        }
#endif
        for (const char *r : relative)
            paths.push_back(r);
        return paths;
    }

    struct Dictionary
    {
        vector<bool> words = vector<bool>(26 * 26 * 26, false);
        bool loaded = false;

        static int index(char a, char b, char c)
        {
            return ((a - 'A') * 26 + (b - 'A')) * 26 + (c - 'A');
        }

        Dictionary(bool allow_reversed)
        {
            for (const string &path : dictionary_paths())
            {
                ifstream file(path);
                if (!file)
                    continue;

                string line;
                while (getline(file, line))
                {
                    string w;
                    for (char ch : line)
                        if (isalpha(static_cast<unsigned char>(ch)))
                            w += static_cast<char>(toupper(static_cast<unsigned char>(ch)));
                    if (w.size() != 3)
                        continue;
                    words[index(w[0], w[1], w[2])] = true;
                    if (allow_reversed)
                        words[index(w[2], w[1], w[0])] = true;
                    loaded = true;
                }
                if (loaded)
                    break;
            }
        }
    };

    const Dictionary &dictionary(bool allow_reversed)
    {
        static const Dictionary dict(allow_reversed);
        return dict;
    }

    bool is_letter(char ch)
    {
        return ch >= 'A' && ch <= 'Z';
    }
}

// ==================== WordBoard ====================

WordBoard::WordBoard() : Board<char>(3, 3, BLANK)
{
    dictionary(ALLOW_REVERSED); // load dic.txt once
}

bool WordBoard::dictionary_loaded()
{
    return dictionary(ALLOW_REVERSED).loaded;
}

bool WordBoard::line_is_word(int r, int c, int dr, int dc) const
{
    char a = board[r][c];
    char b = board[r + dr][c + dc];
    char d = board[r + 2 * dr][c + 2 * dc];
    if (!is_letter(a) || !is_letter(b) || !is_letter(d))
        return false;
    return dictionary(ALLOW_REVERSED).words[Dictionary::index(a, b, d)];
}

bool WordBoard::update_board(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char letter = static_cast<char>(toupper(static_cast<unsigned char>(move.get_symbol())));

    if (!is_letter(letter) || !in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = letter;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const Player<char> &) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (line_is_word(i, 0, 0, 1) || line_is_word(0, i, 1, 0))
            return true;
    }
    return line_is_word(0, 0, 1, 1) || line_is_word(0, 2, 1, -1);
}

bool WordBoard::is_draw(const Player<char> &player) const
{
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<Board<char>> WordBoard::clone() const
{
    return make_unique<WordBoard>(*this);
}

vector<Move<char>> WordBoard::get_valid_moves(char) const
{
    vector<Move<char>> moves;
    moves.reserve((rows * columns - n_moves) * 26);

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                {
                    moves.emplace_back(i, j, letter);
                }
            }
        }
    }
    return moves;
}

bool WordBoard::would_form_word(int x, int y, char letter) const
{
    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    const Dictionary &dict = dictionary(ALLOW_REVERSED);
    auto cell = [&](int r, int c)
    { return (r == x && c == y) ? letter : board[r][c]; };

    auto check = [&](int r, int c, int dr, int dc)
    {
        char a = cell(r, c), b = cell(r + dr, c + dc), d = cell(r + 2 * dr, c + 2 * dc);
        return is_letter(a) && is_letter(b) && is_letter(d) && dict.words[Dictionary::index(a, b, d)];
    };

    if (check(x, 0, 0, 1) || check(0, y, 1, 0))
        return true;
    if (x == y && check(0, 0, 1, 1))
        return true;
    return x + y == 2 && check(0, 2, 1, -1);
}

bool WordBoard::can_win_now() const
{
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                for (char letter = 'A'; letter <= 'Z'; ++letter)
                    if (would_form_word(i, j, letter))
                        return true;
    return false;
}

// ==================== WordMinimaxPlayer ====================

WordMinimaxPlayer::WordMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

namespace
{
    // Moves after which the opponent cannot complete a word on their turn.
    vector<Move<char>> safe_moves(WordBoard &board, char any_symbol)
    {
        vector<Move<char>> safe;
        for (const auto &move : board.get_valid_moves(any_symbol))
        {
            board.update_board(move);
            bool full = board.get_n_moves() == board.get_rows() * board.get_columns();
            if (full || !board.can_win_now())
                safe.push_back(move);
            board.undo_move(move);
        }
        return safe;
    }
}

// The side to move wins at once if it can complete a word. Otherwise it may only play
// "safe" letters (ones that leave no word for the opponent); with none left it loses.
int WordMinimaxPlayer::minimax(WordBoard &sim_board, int depth, bool is_maximizing,
                               int alpha, int beta, int &nodes) const
{
    ++nodes;
    if (sim_board.can_win_now())
        return is_maximizing ? 10 - depth : depth - 10;
    if (sim_board.get_n_moves() == sim_board.get_rows() * sim_board.get_columns())
        return 0;
    if (nodes > NODE_LIMIT)
        return 0;

    vector<Move<char>> safe = safe_moves(sim_board, this->symbol);
    if (safe.empty())
        return is_maximizing ? depth - 10 : 10 - depth;

    int best_score = is_maximizing ? -INF : INF;
    for (const auto &move : safe)
    {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !is_maximizing, alpha, beta, nodes);
        sim_board.undo_move(move);

        if (is_maximizing)
        {
            best_score = max(best_score, score);
            alpha = max(alpha, best_score);
        }
        else
        {
            best_score = min(best_score, score);
            beta = min(beta, best_score);
        }
        if (alpha >= beta)
            break;
    }
    return best_score;
}

optional<Move<char>> WordMinimaxPlayer::choose_move()
{
    const Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<Board<char>> cloned = board->clone();
    WordBoard *sim_board = dynamic_cast<WordBoard *>(cloned.get());
    if (!sim_board)
        return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;

    // 1. Complete a word if possible.
    for (const auto &move : candidates)
    {
        if (sim_board->would_form_word(move.get_x(), move.get_y(), move.get_symbol()))
            return move;
    }

    // 2. Never leave the opponent a word.
    vector<Move<char>> safe = safe_moves(*sim_board, this->symbol);
    if (safe.empty())
    {
        // Every move loses: play anything.
        uniform_int_distribution<size_t> any(0, candidates.size() - 1);
        return candidates[any(rng)];
    }

    // 3. Near the end of the game, search it out completely.
    int empties = sim_board->get_rows() * sim_board->get_columns() - sim_board->get_n_moves();
    vector<Move<char>> best_moves;
    if (empties <= EXACT_EMPTIES)
    {
        int nodes = 0;
        int best_score = -INF;
        for (const auto &move : safe)
        {
            sim_board->update_board(move);
            int score = minimax(*sim_board, 0, false, -INF, INF, nodes);
            sim_board->undo_move(move);

            if (score > best_score)
            {
                best_score = score;
                best_moves.clear();
            }
            if (score == best_score)
                best_moves.push_back(move);
        }
    }
    else
    {
        best_moves = safe;
    }

    uniform_int_distribution<size_t> pick(0, best_moves.size() - 1);
    return best_moves[pick(rng)];
}

// ==================== WordConsoleUI ====================

WordConsoleUI::WordConsoleUI()
    : ConsoleUI<char>(2)
{
}

array<shared_ptr<Player<char>>, 2> WordConsoleUI::setup_players()
{
    auto create_player = [this](const string &label, char symbol) -> shared_ptr<Player<char>>
    {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<WordMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1", '1'),
        create_player("Player 2", '2')};
}

optional<Move<char>> WordConsoleUI::get_human_move(const Player<char> &player)
{
    int x, y;
    char letter;
    cout << "\n"
         << player.get_name() << ", Enter x (0 to 2), y (0 to 2) and a letter: ";

    while (!(cin >> x >> y >> letter) || x < 0 || x > 2 || y < 0 || y > 2 ||
           !isalpha(static_cast<unsigned char>(letter)))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        cout << "Please enter two numbers between 0 and 2 and a letter (example: 1 1 A): ";
    }

    return Move<char>(x, y, static_cast<char>(toupper(static_cast<unsigned char>(letter))));
}

void run_word_tic_tac_toe_game()
{
    if (!WordBoard::dictionary_loaded())
    {
        cout << "Could not find Assets/text/dic.txt (the word list). Word Tic-Tac-Toe cannot start.\n";
        return;
    }

    auto board = make_shared<WordBoard>();
    auto ui = make_shared<WordConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
