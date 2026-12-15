#include "Dimond_Game.h"
#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <limits>
#include <utility>

using namespace std;

struct LineInfo
{
    int length;
    int dir_index;
    vector<pair<int, int>> cells;
};

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(7, 7, BLANK) {}

bool DiamondBoard::in_diamond(int r, int c)
{
    return (abs(r - 3) + abs(c - 3)) <= 3;
}

bool DiamondBoard::is_valid_cell(int x, int y) const
{
    return x >= 0 && x < rows && y >= 0 && y < columns && in_diamond(x, y);
}

bool DiamondBoard::update_board(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    if (!is_valid_cell(x, y) || board[x][y] != BLANK)
    {
        return false;
    }
    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    if (!is_valid_cell(x, y) || board[x][y] == BLANK)
    {
        return false;
    }
    board[x][y] = BLANK;
    n_moves--;
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char> &player) const
{
    char sym = player.get_symbol();
    const int dx[4] = {0, 1, 1, 1};
    const int dy[4] = {1, 0, 1, -1};

    vector<LineInfo> lines_of_3;
    vector<LineInfo> lines_of_4;

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < columns; ++c)
        {
            if (board[r][c] != sym)
                continue;

            for (int d = 0; d < 4; ++d)
            {
                vector<pair<int, int>> cells3;
                bool ok3 = true;
                for (int step = 0; step < 3; ++step)
                {
                    int nr = r + step * dx[d];
                    int nc = c + step * dy[d];
                    if (!is_valid_cell(nr, nc) || board[nr][nc] != sym)
                    {
                        ok3 = false;
                        break;
                    }
                    cells3.push_back({nr, nc});
                }
                if (ok3)
                {
                    lines_of_3.push_back({3, d, cells3});
                }

                vector<pair<int, int>> cells4;
                bool ok4 = true;
                for (int step = 0; step < 4; ++step)
                {
                    int nr = r + step * dx[d];
                    int nc = c + step * dy[d];
                    if (!is_valid_cell(nr, nc) || board[nr][nc] != sym)
                    {
                        ok4 = false;
                        break;
                    }
                    cells4.push_back({nr, nc});
                }
                if (ok4)
                {
                    lines_of_4.push_back({4, d, cells4});
                }
            }
        }
    }

    for (const auto &l3 : lines_of_3)
    {
        for (const auto &l4 : lines_of_4)
        {
            if (l3.dir_index != l4.dir_index)
            {
                return true;
            }
        }
    }

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char> &player) const
{
    return (n_moves == 25) && !is_win(player);
}

unique_ptr<bgf::Board<char>> DiamondBoard::clone() const
{
    return make_unique<DiamondBoard>(*this);
}

vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const
{
    vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < columns; ++c)
        {
            if (is_valid_cell(r, c) && board[r][c] == BLANK)
            {
                moves.push_back({r, c, symbol});
            }
        }
    }
    return moves;
}

DiamondMinimaxPlayer::DiamondMinimaxPlayer(string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI)
{
}

char DiamondMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::evaluate(const bgf::Board<char> &b) const
{
    const char me = this->symbol;
    const char opp = opponent_symbol();
    const int dx[4] = {0, 1, 1, 1};
    const int dy[4] = {1, 0, 1, -1};
    const int weight[5] = {0, 1, 6, 30, 120};

    int score = 0;
    for (int r = 0; r < b.get_rows(); ++r)
    {
        for (int c = 0; c < b.get_columns(); ++c)
        {
            for (int d = 0; d < 4; ++d)
            {
                for (int len = 3; len <= 4; ++len)
                {
                    int er = r + (len - 1) * dx[d];
                    int ec = c + (len - 1) * dy[d];
                    if (er < 0 || er >= b.get_rows() || ec < 0 || ec >= b.get_columns())
                        continue;

                    // skip windows that touch cells outside the diamond
                    bool inside = true;
                    for (int k = 0; k < len; ++k)
                    {
                        if (!DiamondBoard::in_diamond(r + k * dx[d], c + k * dy[d]))
                        {
                            inside = false;
                            break;
                        }
                    }
                    if (!inside)
                        continue;

                    int mine = 0, theirs = 0;
                    for (int k = 0; k < len; ++k)
                    {
                        char cell = b.get_cell(r + k * dx[d], c + k * dy[d]);
                        if (cell == me)
                            ++mine;
                        else if (cell == opp)
                            ++theirs;
                    }
                    if (theirs == 0)
                        score += weight[mine];
                    if (mine == 0)
                        score -= weight[theirs];
                }
            }
        }
    }
    return score;
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char> &sim_board, int depth, int alpha, int beta, bool is_maximizing) const
{
    const int WIN_SCORE = 10000;

    bgf::Player<char> self_probe(this->name, this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp_probe("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe))
        return depth - WIN_SCORE;
    if (sim_board.is_draw(self_probe))
        return 0;
    if (depth >= MAX_DEPTH)
        return evaluate(sim_board);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    vector<bgf::Move<char>> moves = sim_board.get_valid_moves(mover);

    if (is_maximizing)
    {
        int best_score = numeric_limits<int>::min();
        for (const auto &move : moves)
        {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, alpha, beta, false));
            sim_board.undo_move(move);
            alpha = max(alpha, best_score);
            if (alpha >= beta)
                break;
        }
        return best_score;
    }
    else
    {
        int best_score = numeric_limits<int>::max();
        for (const auto &move : moves)
        {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, alpha, beta, true));
            sim_board.undo_move(move);
            beta = min(beta, best_score);
            if (alpha >= beta)
                break;
        }
        return best_score;
    }
}

optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move()
{
    const bgf::Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board)
        return nullopt;

    vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;

    const int center_r = sim_board->get_rows() / 2;
    const int center_c = sim_board->get_columns() / 2;
    sort(candidates.begin(), candidates.end(),
         [&](const bgf::Move<char> &a, const bgf::Move<char> &b)
         {
             int da = abs(a.get_x() - center_r) + abs(a.get_y() - center_c);
             int db = abs(b.get_x() - center_r) + abs(b.get_y() - center_c);
             return da < db;
         });

    int best_score = numeric_limits<int>::min();
    optional<bgf::Move<char>> best_move = nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, best_score, numeric_limits<int>::max(), false);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

DiamondConsoleUI::DiamondConsoleUI() : bgf::ConsoleUI<char>(3) {}

array<shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players()
{
    auto create_player = [this](int index, char symbol) -> shared_ptr<bgf::Player<char>>
    {
        string name = prompt_player_name("Player " + to_string(index) + " (" + string(1, symbol) + ")");
        bgf::PlayerType type = prompt_player_type("Player " + to_string(index));

        switch (type)
        {
        case bgf::PlayerType::RANDOM:
            return make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return make_shared<DiamondMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
    };

    return {create_player(1, 'X'), create_player(2, 'O')};
}

optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char> &player)
{
    int x, y;
    cout << player.get_name() << " (" << player.get_symbol() << "), enter row and column (0 to 6): ";
    if (!(cin >> x >> y))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }
    return bgf::Move<char>{x, y, player.get_symbol()};
}

void run_diamond_game_console()
{
    auto board = make_shared<DiamondBoard>();
    auto ui = make_shared<DiamondConsoleUI>();
    auto players = ui->setup_players();
    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}