#include "_5x5TicTacToe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace bgf;
using namespace std;

namespace
{
    constexpr int INF = 1000000;

    // Moves that complete more sequences first, then moves nearer the centre:
    // good moves first means more alpha-beta cut-offs.
    void order_moves(const _5x5Board &board, vector<Move<char>> &moves)
    {
        vector<pair<int, Move<char>>> keyed;
        keyed.reserve(moves.size());
        for (const auto &m : moves)
        {
            int key = board.gain_at(m.get_x(), m.get_y(), m.get_symbol()) * 100 -
                      (abs(m.get_x() - 2) + abs(m.get_y() - 2));
            keyed.emplace_back(key, m);
        }
        stable_sort(keyed.begin(), keyed.end(),
                    [](const auto &a, const auto &b)
                    { return a.first > b.first; });
        for (size_t i = 0; i < moves.size(); ++i)
            moves[i] = keyed[i].second;
    }

    // How many plies the AI looks ahead; it plays the end of the game perfectly.
    int pick_depth(int remaining_moves)
    {
        if (remaining_moves <= 9)
            return remaining_moves;
        if (remaining_moves <= 14)
            return 5;
        return 4;
    }
}

// ==================== _5x5Board ====================

_5x5Board::_5x5Board() : Board<char>(5, 5, BLANK)
{
}

bool _5x5Board::is_over() const
{
    return n_moves >= TOTAL_MOVES;
}

int _5x5Board::gain_at(int x, int y, char symbol) const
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

            bool all_same = true;
            for (int i = 0; i < 3 && all_same; ++i)
            {
                int r = sr + i * dr[d], c = sc + i * dc[d];
                char ch = (r == x && c == y) ? symbol : board[r][c];
                all_same = (ch == symbol);
            }
            if (all_same)
                ++count;
        }
    }
    return count;
}

int _5x5Board::best_gain(char symbol) const
{
    int best = 0;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                best = max(best, gain_at(i, j, symbol));
    return best;
}

bool _5x5Board::update_board(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (is_over() || (sym != 'X' && sym != 'O') || !in_bounds(x, y) || board[x][y] != BLANK)
    {
        return false;
    }

    board[x][y] = sym;
    ++n_moves;
    (sym == 'X' ? score_x : score_o) += gain_at(x, y, sym);
    return true;
}

bool _5x5Board::undo_move(const Move<char> &move)
{
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK)
    {
        return false;
    }

    // Moves are undone in reverse order, so every sequence through this
    // square was completed by the move being undone.
    char sym = board[x][y];
    (sym == 'X' ? score_x : score_o) -= gain_at(x, y, sym);

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int _5x5Board::get_score(char symbol) const
{
    return symbol == 'X' ? score_x : score_o;
}

bool _5x5Board::is_win(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'X' && s != 'O')
        return false;
    return is_over() && get_score(s) > get_score(s == 'X' ? 'O' : 'X');
}

bool _5x5Board::is_lose(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'X' && s != 'O')
        return false;
    return is_over() && get_score(s) < get_score(s == 'X' ? 'O' : 'X');
}

bool _5x5Board::is_draw(const Player<char> &player) const
{
    char s = player.get_symbol();
    if (s != 'X' && s != 'O')
        return false;
    return is_over() && get_score(s) == get_score(s == 'X' ? 'O' : 'X');
}

unique_ptr<Board<char>> _5x5Board::clone() const
{
    return make_unique<_5x5Board>(*this);
}

vector<Move<char>> _5x5Board::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    if (is_over() || (symbol != 'X' && symbol != 'O'))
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

// ==================== _5x5MinimaxPlayer ====================

_5x5_AI_Player::_5x5_AI_Player(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

char _5x5_AI_Player::_5x5_AI_Player::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Score difference, plus what the side to move can grab right away
// (otherwise the search would not see open pairs at its horizon).
int _5x5_AI_Player::_5x5_AI_Player::evaluate(const _5x5Board &sim_board, bool is_maximizing) const
{
    int diff = sim_board.get_score(this->symbol) - sim_board.get_score(opponent_symbol());
    int gain = sim_board.best_gain(is_maximizing ? this->symbol : opponent_symbol());
    return diff * 100 + (is_maximizing ? gain : -gain) * 90;
}

int _5x5_AI_Player::_5x5_AI_Player::minimax(_5x5Board &sim_board, int depth, int depth_limit,
                                            bool is_maximizing, int alpha, int beta) const
{
    if (sim_board.is_over())
    {
        int diff = sim_board.get_score(this->symbol) - sim_board.get_score(opponent_symbol());
        if (diff > 0)
            return 10000 + diff;
        if (diff < 0)
            return -10000 + diff;
        return 0;
    }
    if (depth >= depth_limit)
        return evaluate(sim_board, is_maximizing);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    vector<Move<char>> moves = sim_board.get_valid_moves(mover);
    order_moves(sim_board, moves);

    int best_score = is_maximizing ? -INF : INF;
    for (const auto &move : moves)
    {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, depth_limit, !is_maximizing, alpha, beta);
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

optional<Move<char>> _5x5_AI_Player::_5x5_AI_Player::choose_move()
{
    const Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<Board<char>> cloned = board->clone();
    _5x5Board *sim_board = dynamic_cast<_5x5Board *>(cloned.get());
    if (!sim_board)
        return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;
    order_moves(*sim_board, candidates);

    int depth_limit = pick_depth(24 - sim_board->get_n_moves() - 1);
    int best_score = -INF;
    optional<Move<char>> best_move = nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, depth_limit, false, best_score, INF);
        sim_board->undo_move(move);

        if (!best_move || score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== _5x5ConsoleUI ====================

_5x5ConsoleUI::_5x5ConsoleUI()
    : ConsoleUI<char>(2)
{
}

array<shared_ptr<Player<char>>, 2> _5x5ConsoleUI::setup_players()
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
            return make_shared<_5x5_AI_Player>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')};
}

optional<Move<char>> _5x5ConsoleUI::get_human_move(const Player<char> &player)
{
    int x, y;
    cout << "\n"
         << player.get_name() << " (" << player.get_symbol()
         << "), Enter x (0 to 4) and y (0 to 4): ";

    while (!(cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4)
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid input.\n";
        cout << "Please enter two numbers between 0 and 4: ";
    }

    return Move<char>(x, y, player.get_symbol());
}

void run_5x5_tic_tac_toe_game()
{
    auto board = make_shared<_5x5Board>();
    auto ui = make_shared<_5x5ConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
