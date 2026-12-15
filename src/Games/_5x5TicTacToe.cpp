#include "_5x5TicTacToe.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>

using namespace bgf;
using namespace std;

// A number bigger than any possible score
const int INF = 1000000;

// ==================== _5x5Board ====================

_5x5Board::_5x5Board() : Board<char>(5, 5, BLANK)
{
}

char _5x5Board::other_symbol(char symbol) const
{
    if (symbol == 'X')
        return 'O';
    return 'X';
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
            int start_r = x - k * dr[d], start_c = y - k * dc[d];
            int end_r = start_r + 2 * dr[d], end_c = start_c + 2 * dc[d];
            if (!in_bounds(start_r, start_c) || !in_bounds(end_r, end_c))
                continue;

            bool all_same = true;
            for (int i = 0; i < 3 && all_same; ++i)
            {
                int r = start_r + i * dr[d], c = start_c + i * dc[d];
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
    int value = diff * 100;

    if (is_maximizing)
        value = value + sim_board.best_gain(this->symbol) * 90;
    else
        value = value - sim_board.best_gain(opponent_symbol()) * 90;

    return value;
}

void _5x5_AI_Player::order_moves(const _5x5Board &board, vector<Move<char>> &moves) const
{
    vector<Move<char>> ordered;
    int count = moves.size();

    // 1) moves that complete at least one sequence
    for (int i = 0; i < count; ++i)
    {
        if (board.gain_at(moves[i].get_x(), moves[i].get_y(), moves[i].get_symbol()) > 0)
            ordered.push_back(moves[i]);
    }

    // 2) all the other moves: the centre first, then the ring around it, then the edge
    for (int ring = 0; ring <= 2; ++ring)
    {
        for (int i = 0; i < count; ++i)
        {
            int dx = abs(moves[i].get_x() - 2);
            int dy = abs(moves[i].get_y() - 2);
            int distance = dx;
            if (dy > dx)
                distance = dy;

            int gain = board.gain_at(moves[i].get_x(), moves[i].get_y(), moves[i].get_symbol());
            if (distance == ring && gain == 0)
                ordered.push_back(moves[i]);
        }
    }

    moves = ordered;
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

    char mover = opponent_symbol();
    if (is_maximizing)
        mover = this->symbol;

    vector<Move<char>> moves = sim_board.get_valid_moves(mover);
    order_moves(sim_board, moves);

    int best_score = INF;
    if (is_maximizing)
        best_score = -INF;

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

        // The other player will never let the game reach this position
        if (alpha >= beta)
            break;
    }
    return best_score;
}

optional<Move<char>> _5x5_AI_Player::choose_move()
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

    // How many moves ahead to look: more when the board is nearly full.
    // With 9 moves or fewer left, the AI plays the rest of the game perfectly.
    int remaining = 24 - sim_board->get_n_moves() - 1;
    int depth_limit = 4;
    if (remaining <= 14)
        depth_limit = 5;
    if (remaining <= 9)
        depth_limit = remaining;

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
