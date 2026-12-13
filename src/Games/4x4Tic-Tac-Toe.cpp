#include "4x4Tic-Tac-Toe.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

// ==================== fourXfourBoard ====================

fourXfourBoard::fourXfourBoard() : Board<char>(4, 4, BLANK)
{
    board[0][0] = 'O';
    board[0][1] = 'X';
    board[0][2] = 'O';
    board[0][3] = 'X';
    board[3][0] = 'X';
    board[3][1] = 'O';
    board[3][2] = 'X';
    board[3][3] = 'O';

    n_moves = 8;
}

bool fourXfourBoard::update_board(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK)
        return false;

    if (!move.has_origin())
        return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();

    if (!in_bounds(fx, fy) || board[fx][fy] != sym)
        return false;
    int dx = abs(fx - x), dy = abs(fy - y);
    if (dx + dy != 1)
        return false;

    board[fx][fy] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool fourXfourBoard::undo_move(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();
    if (!in_bounds(x, y) || board[x][y] == BLANK)
        return false;
    if (!move.has_origin())
        return false;
    int fx = *move.get_from_x();
    int fy = *move.get_from_y();

    if (!in_bounds(fx, fy) || board[fx][fy] != BLANK)
        return false;
    board[x][y] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool fourXfourBoard::count_line(int x, int y, int dx, int dy, char s, int need) const
{
    for (int k = 0; k < need; k++)
    {
        int nx = x + dx * k, ny = y + dy * k;
        if (!in_bounds(nx, ny) || board[nx][ny] != s)
            return false;
    }
    return true;
}

bool fourXfourBoard::is_win(const Player<char> &player) const
{
    char s = player.get_symbol();
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (count_line(i, j, 0, 1, s, 3))
                return true;
            if (count_line(i, j, 1, 0, s, 3))
                return true;
            if (count_line(i, j, 1, 1, s, 3))
                return true;
            if (count_line(i, j, 1, -1, s, 3))
                return true;
        }
    }
    return false;
}

bool fourXfourBoard::is_draw(const Player<char> &player) const
{
    if (is_win(player))
        return false;
    return get_valid_moves(player.get_symbol()).empty();
}

unique_ptr<Board<char>> fourXfourBoard::clone() const
{
    return make_unique<fourXfourBoard>(*this);
}

vector<Move<char>> fourXfourBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    static const int dx[4] = {1, -1, 0, 0};
    static const int dy[4] = {0, 0, 1, -1};
    for (int i = 0; i < 4; i++)
    {
        for (int j = 0; j < 4; j++)
        {
            if (board[i][j] != symbol)
                continue;

            for (int d = 0; d < 4; d++)
            {
                int nx = i + dx[d], ny = j + dy[d];
                if (in_bounds(nx, ny) && board[nx][ny] == BLANK)
                {
                    moves.emplace_back(nx, ny, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ==================== Minimax AI ====================

fourXfourMinimaxPlayer::fourXfourMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI) {}

char fourXfourMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

int fourXfourMinimaxPlayer::minimax(Board<char> &sim, int depth, int alpha, int beta,
                                    bool maximizing,
                                    const Player<char> &self, const Player<char> &opp) const
{
    if (sim.is_win(self))
        return 10 - depth;
    if (sim.is_win(opp))
        return depth - 10;
    if (depth >= MAX_DEPTH)
        return 0;

    auto moves = sim.get_valid_moves(maximizing ? self.get_symbol() : opp.get_symbol());
    if (moves.empty())
        return 0;

    if (maximizing)
    {
        int best = numeric_limits<int>::min();
        for (const auto &m : moves)
        {
            if (!sim.update_board(m))
                continue;
            best = max(best, minimax(sim, depth + 1, alpha, beta, false, self, opp));
            sim.undo_move(m);
            alpha = max(alpha, best);
            if (alpha >= beta)
                break;
        }
        return best;
    }
    else
    {
        int best = numeric_limits<int>::max();
        for (const auto &m : moves)
        {
            if (!sim.update_board(m))
                continue;
            best = min(best, minimax(sim, depth + 1, alpha, beta, true, self, opp));
            sim.undo_move(m);
            beta = min(beta, best);
            if (alpha >= beta)
                break;
        }
        return best;
    }
}

optional<Move<char>> fourXfourMinimaxPlayer::choose_move()
{
    const Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    auto sim = board->clone();
    if (!sim)
        return nullopt;

    auto candidates = sim->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;

    Player<char> self_probe("Self", this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opp", opponent_symbol(), PlayerType::HUMAN);

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move;

    for (const auto &m : candidates)
    {
        if (!sim->update_board(m))
            continue;
        int score = minimax(*sim, 1, numeric_limits<int>::min(), numeric_limits<int>::max(),
                            false, self_probe, opp_probe);
        sim->undo_move(m);
        if (score > best_score)
        {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

// ==================== fourXfourConsoleUI ====================

fourXfourConsoleUI::fourXfourConsoleUI()
    : ConsoleUI<char>(3) {}

array<shared_ptr<Player<char>>, 2> fourXfourConsoleUI::setup_players()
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
            return make_shared<fourXfourMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

optional<Move<char>> fourXfourConsoleUI::get_human_move(const Player<char> &player)
{
    int fx, fy, tx, ty;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), enter from (x, y) to New (x, y): ";

    while (!(cin >> fx >> fy >> tx >> ty) ||
           fx < 0 || fx > 3 || fy < 0 || fy > 3 ||
           tx < 0 || tx > 3 || ty < 0 || ty > 3)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input. Please enter 4 numbers between 0 and 3 (e.g., 3 0 2 0): ";
    }

    return Move<char>(tx, ty, player.get_symbol(), fx, fy);
}

void run_4x4_tic_tac_toe_game()
{
    auto board = make_shared<fourXfourBoard>();
    auto ui = make_shared<fourXfourConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}