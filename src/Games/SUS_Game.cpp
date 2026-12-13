#include "SUS_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

// ==================== SUSBoard ====================

SUSBoard::SUSBoard() : Board<char>(3, 3, BLANK)
{
}

bool SUSBoard::is_full() const
{
    return n_moves == rows * columns;
}

// Number of complete S-U-S lines that contain square (x, y).
int SUSBoard::count_sus_through(int x, int y) const
{
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};
    int count = 0;

    for (int d = 0; d < 4; ++d)
    {
        for (int k = 0; k < 3; ++k)
        {
            int sr = x - k * dr[d], sc = y - k * dc[d];
            int er = sr + 2 * dr[d], ec = sc + 2 * dc[d];
            if (!in_bounds(sr, sc) || !in_bounds(er, ec))
                continue;
            if (board[sr][sc] == 'S' &&
                board[sr + dr[d]][sc + dc[d]] == 'U' &&
                board[er][ec] == 'S')
                ++count;
        }
    }
    return count;
}

bool SUSBoard::update_board(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if ((sym != 'S' && sym != 'U') || !in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;

    // Any complete line through this square was completed by this move.
    (sym == 'S' ? score_s : score_u) += count_sus_through(x, y);
    return true;
}

bool SUSBoard::undo_move(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    // Moves are undone in reverse order (as minimax does), so every complete
    // line through this square was completed by the move being undone.
    char sym = board[x][y];
    (sym == 'S' ? score_s : score_u) -= count_sus_through(x, y);

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SUSBoard::get_score(char symbol) const
{
    return symbol == 'S' ? score_s : score_u;
}

bool SUSBoard::is_win(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'S' && s != 'U')
        return false;
    char other = (s == 'S') ? 'U' : 'S';
    return is_full() && get_score(s) > get_score(other);
}

bool SUSBoard::is_lose(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'S' && s != 'U')
        return false;
    char other = (s == 'S') ? 'U' : 'S';
    return is_full() && get_score(s) < get_score(other);
}

bool SUSBoard::is_draw(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'S' && s != 'U')
        return false;
    char other = (s == 'S') ? 'U' : 'S';
    return is_full() && get_score(s) == get_score(other);
}

unique_ptr<Board<char>> SUSBoard::clone() const
{
    return make_unique<SUSBoard>(*this);
}

vector<Move<char>> SUSBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    if (symbol != 'S' && symbol != 'U')
        return moves;
    moves.reserve(rows * columns - n_moves);

    for (int i = 0; i < rows; ++i)
    {
        for (int j = 0; j < columns; ++j)
        {
            if (board[i][j] == BLANK)
            {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

// ==================== SUSMinimaxPlayer ====================

SUSMinimaxPlayer::SUSMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

char SUSMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'S') ? 'U' : 'S';
}

int SUSMinimaxPlayer::minimax(Board<char> &sim_board, int depth, bool is_maximizing) const
{
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    // The game only ends when the board is full, so the search always runs to the end.
    if (sim_board.is_win(self_probe))
        return 10 - depth;
    if (sim_board.is_win(opp_probe))
        return depth - 10;
    if (sim_board.is_draw(self_probe))
        return 0;

    if (is_maximizing)
    {
        int best_score = numeric_limits<int>::min();
        for (const auto &move : sim_board.get_valid_moves(this->symbol))
        {
            sim_board.update_board(move);
            best_score = max(best_score, minimax(sim_board, depth + 1, false));
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else
    {
        int best_score = numeric_limits<int>::max();
        for (const auto &move : sim_board.get_valid_moves(opponent_symbol()))
        {
            sim_board.update_board(move);
            best_score = min(best_score, minimax(sim_board, depth + 1, true));
            sim_board.undo_move(move);
        }
        return best_score;
    }
}

optional<Move<char>> SUSMinimaxPlayer::choose_move()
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

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUSConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : ConsoleUI<char>(2)
{
}

array<shared_ptr<Player<char>>, 2> SUSConsoleUI::setup_players()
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
            return make_shared<SUSMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (always S)", 'S'),
        create_player("Player 2 (always U)", 'U')};
}

optional<Move<char>> SUSConsoleUI::get_human_move(const Player<char> &player)
{
    int x, y;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), Enter x (0 to 2) and y (0 to 2): ";

    while (!(cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        cout << "Please enter two numbers between 0 and 2: ";
    }

    return Move<char>(x, y, player.get_symbol());
}

void run_sus_game()
{
    auto board = make_shared<SUSBoard>();
    auto ui = make_shared<SUSConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
