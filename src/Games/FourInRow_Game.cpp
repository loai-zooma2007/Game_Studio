#include "FourInRow_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

namespace
{
    // Try the centre column first: better moves first means more alpha-beta cut-offs.
    void order_moves(vector<Move<char>> &moves)
    {
        stable_sort(moves.begin(), moves.end(), [](const Move<char> &a, const Move<char> &b)
                    { return abs(a.get_y() - 3) < abs(b.get_y() - 3); });
    }
}

// ==================== FourInRowBoard ====================

FourInRowBoard::FourInRowBoard() : Board<char>(6, 7, BLANK)
{
}

bool FourInRowBoard::update_board(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if ((sym != 'X' && sym != 'O') || !in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    // Gravity: the square below must already be filled (or this is the bottom row).
    if (x != rows - 1 && board[x + 1][y] == BLANK)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourInRowBoard::undo_move(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    // Only the top piece of a column can be removed.
    if (!in_bounds(x, y) || board[x][y] == BLANK || (x > 0 && board[x - 1][y] != BLANK))
    {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInRowBoard::has_four(char symbol) const
{
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};

    for (int r = 0; r < rows; ++r)
    {
        for (int c = 0; c < columns; ++c)
        {
            for (int d = 0; d < 4; ++d)
            {
                if (!in_bounds(r + 3 * dr[d], c + 3 * dc[d]))
                    continue;
                int k = 0;
                while (k < 4 && board[r + k * dr[d]][c + k * dc[d]] == symbol)
                    ++k;
                if (k == 4)
                    return true;
            }
        }
    }
    return false;
}

bool FourInRowBoard::is_win(const Player<char> &player) const
{
    return has_four(player.get_symbol());
}

bool FourInRowBoard::is_draw(const Player<char> &player) const
{
    return n_moves == rows * columns && !is_win(player);
}

unique_ptr<Board<char>> FourInRowBoard::clone() const
{
    return make_unique<FourInRowBoard>(*this);
}

// One legal move per column that is not full: the lowest empty square.
vector<Move<char>> FourInRowBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    if (symbol != 'X' && symbol != 'O')
        return moves;
    moves.reserve(columns);

    for (int j = 0; j < columns; ++j)
    {
        for (int i = rows - 1; i >= 0; --i)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
                break;
            }
        }
    }
    return moves;
}

// ==================== FourInRowMinimaxPlayer ====================

FourInRowMinimaxPlayer::FourInRowMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

char FourInRowMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Heuristic for positions the search cannot finish: reward open lines of four
// that only contain our marks, punish the opponent's, and prefer the centre column.
int FourInRowMinimaxPlayer::evaluate(const Board<char> &sim_board) const
{
    const auto &m = sim_board.get_board_matrix();
    const char self = this->symbol;
    const char other = opponent_symbol();
    const int weights[] = {0, 1, 9, 60, 1000};
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};

    int value = 0;
    for (int r = 0; r < sim_board.get_rows(); ++r)
    {
        if (m[r][3] == self)
            value += 3;
        if (m[r][3] == other)
            value -= 3;

        for (int c = 0; c < sim_board.get_columns(); ++c)
        {
            for (int d = 0; d < 4; ++d)
            {
                if (!sim_board.in_bounds(r + 3 * dr[d], c + 3 * dc[d]))
                    continue;
                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; ++k)
                {
                    char ch = m[r + k * dr[d]][c + k * dc[d]];
                    mine += (ch == self);
                    theirs += (ch == other);
                }
                if (theirs == 0)
                    value += weights[mine];
                if (mine == 0)
                    value -= weights[theirs];
            }
        }
    }
    return value;
}

int FourInRowMinimaxPlayer::minimax(Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const
{
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return WIN_SCORE - depth;
    if (sim_board.is_win(opp_probe))
        return depth - WIN_SCORE;
    if (sim_board.is_draw(self_probe))
        return 0;
    if (depth >= MAX_DEPTH)
        return evaluate(sim_board);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    vector<Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty())
        return evaluate(sim_board);
    order_moves(moves);

    int best_score = is_maximizing ? -INF : INF;
    for (const auto &move : moves)
    {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !is_maximizing, alpha, beta);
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

optional<Move<char>> FourInRowMinimaxPlayer::choose_move()
{
    const Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board)
        return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;
    order_moves(candidates);

    int best_score = -INF;
    optional<Move<char>> best_move = nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, best_score, INF);
        sim_board->undo_move(move);

        if (!best_move || score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== FourInRowConsoleUI ====================

FourInRowConsoleUI::FourInRowConsoleUI()
    : ConsoleUI<char>(1)
{
}

array<shared_ptr<Player<char>>, 2> FourInRowConsoleUI::setup_players()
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
            return make_shared<FourInRowMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

optional<Move<char>> FourInRowConsoleUI::get_human_move(const Player<char> &player)
{
    int y;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), Enter the column (0 to 6): ";

    while (!(cin >> y) || y < 0 || y > 6)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        cout << "Please enter a column between 0 and 6: ";
    }

    // The board knows where the piece lands in that column.
    const Board<char> *board = player.get_board_ptr();
    if (!board)
        return nullopt;
    for (const auto &move : board->get_valid_moves(player.get_symbol()))
    {
        if (move.get_y() == y)
            return move;
    }
    return nullopt; // column is full: the engine asks again
}

void run_four_in_row_game()
{
    auto board = make_shared<FourInRowBoard>();
    auto ui = make_shared<FourInRowConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
