#include "Vanishing_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

// ==================== VanishingTicTacToeBoard ====================

VanishingTicTacToeBoard::VanishingTicTacToeBoard() : Board<char>(3, 3, ' ')
{
}

bool VanishingTicTacToeBoard::has_winning_line(const vector<vector<char>> &state, char symbol) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (state[i][0] == symbol && state[i][1] == symbol && state[i][2] == symbol)
        {
            return true;
        }

        if (state[0][i] == symbol && state[1][i] == symbol && state[2][i] == symbol)
        {
            return true;
        }
    }

    if (state[0][0] == symbol && state[1][1] == symbol && state[2][2] == symbol)
    {
        return true;
    }

    if (state[0][2] == symbol && state[1][1] == symbol && state[2][0] == symbol)
    {
        return true;
    }

    return false;
}

bool VanishingTicTacToeBoard::update_board(const Move<char> &move)
{
    const int row = move.get_x();
    const int col = move.get_y();
    const char symbol = move.get_symbol();

    if (winningSymbol != ' ' || !in_bounds(row, col) || board[row][col] != ' ' ||
        (symbol != 'X' && symbol != 'O'))
    {
        return false;
    }

    AppliedMove applied{row, col, false, 0, 0, ' ', winningSymbol};

    board[row][col] = symbol;
    moveHistory.push_back({row, col});
    ++n_moves;

    if (has_winning_line(board, symbol))
    {
        winningSymbol = symbol;
        undo_stack.push_back(applied);
        return true;
    }

    // Only 3 marks per player stay: after the 7th mark the oldest one vanishes.
    if (moveHistory.size() > 6)
    {
        const auto oldestMove = moveHistory.front();
        moveHistory.pop_front();
        applied.removed = true;
        applied.removed_row = oldestMove.first;
        applied.removed_col = oldestMove.second;
        applied.removed_symbol = board[oldestMove.first][oldestMove.second];
        board[oldestMove.first][oldestMove.second] = ' ';
    }

    undo_stack.push_back(applied);
    return true;
}

bool VanishingTicTacToeBoard::undo_move(const Move<char> &move)
{
    if (undo_stack.empty())
        return false;

    const AppliedMove applied = undo_stack.back();
    if (applied.row != move.get_x() || applied.col != move.get_y())
        return false; // only the most recent move can be undone
    undo_stack.pop_back();

    if (applied.removed)
    {
        board[applied.removed_row][applied.removed_col] = applied.removed_symbol;
        moveHistory.push_front({applied.removed_row, applied.removed_col});
    }

    board[applied.row][applied.col] = ' ';
    moveHistory.pop_back();
    --n_moves;
    winningSymbol = applied.previous_winner;
    return true;
}

bool VanishingTicTacToeBoard::is_win(const Player<char> &player) const
{
    return winningSymbol == player.get_symbol();
}

bool VanishingTicTacToeBoard::is_draw(const Player<char> &) const
{
    return false;
}

bool VanishingTicTacToeBoard::would_win_after_move(int row, int col, char symbol) const
{
    if (!in_bounds(row, col) || board[row][col] != ' ')
    {
        return false;
    }

    auto simulatedBoard = board;
    simulatedBoard[row][col] = symbol;
    return has_winning_line(simulatedBoard, symbol);
}

unique_ptr<Board<char>> VanishingTicTacToeBoard::clone() const
{
    return make_unique<VanishingTicTacToeBoard>(*this);
}

vector<Move<char>> VanishingTicTacToeBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    if (winningSymbol != ' ')
        return moves;

    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < columns; ++col)
        {
            if (board[row][col] == ' ')
            {
                moves.emplace_back(row, col, symbol);
            }
        }
    }

    return moves;
}

// ==================== VanishingMinimaxPlayer ====================

VanishingMinimaxPlayer::VanishingMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

char VanishingMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'X') ? 'O' : 'X';
}

// Lines that still can become three in a row for one side only; the centre helps.
int VanishingMinimaxPlayer::evaluate(const Board<char> &sim_board) const
{
    const auto &m = sim_board.get_board_matrix();
    const char self = this->symbol;
    const char other = opponent_symbol();
    const int lines[8][3][2] = {
        {{0, 0}, {0, 1}, {0, 2}}, {{1, 0}, {1, 1}, {1, 2}}, {{2, 0}, {2, 1}, {2, 2}},
        {{0, 0}, {1, 0}, {2, 0}}, {{0, 1}, {1, 1}, {2, 1}}, {{0, 2}, {1, 2}, {2, 2}},
        {{0, 0}, {1, 1}, {2, 2}}, {{0, 2}, {1, 1}, {2, 0}}};

    int value = 0;
    if (m[1][1] == self)
        value += 2;
    if (m[1][1] == other)
        value -= 2;

    for (const auto &line : lines)
    {
        int mine = 0, theirs = 0;
        for (const auto &cell : line)
        {
            char ch = m[cell[0]][cell[1]];
            mine += (ch == self);
            theirs += (ch == other);
        }
        if (theirs == 0)
            value += mine * mine;
        if (mine == 0)
            value -= theirs * theirs;
    }
    return value;
}

int VanishingMinimaxPlayer::minimax(Board<char> &sim_board, int depth, bool is_maximizing,
                                    int alpha, int beta) const
{
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return 100 - depth;
    if (sim_board.is_win(opp_probe))
        return depth - 100;
    if (depth >= MAX_DEPTH)
        return evaluate(sim_board);

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    vector<Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty())
        return 0;

    int best_score = is_maximizing ? numeric_limits<int>::min() : numeric_limits<int>::max();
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

optional<Move<char>> VanishingMinimaxPlayer::choose_move()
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
        int score = minimax(*sim_board, 0, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== VanishingTicTacToeConsoleUI ====================

VanishingTicTacToeConsoleUI::VanishingTicTacToeConsoleUI() : ConsoleUI<char>(3)
{
}

array<shared_ptr<Player<char>>, 2> VanishingTicTacToeConsoleUI::setup_players()
{
    array<shared_ptr<Player<char>>, 2> players;
    const array<char, 2> symbols = {'X', 'O'};

    for (int i = 0; i < 2; ++i)
    {
        const string label = (i == 0) ? "Player 1" : "Player 2";
        const string name = prompt_player_name(label);
        const PlayerType type = prompt_player_type(label);

        if (type == PlayerType::RANDOM)
        {
            players[i] = make_shared<RandomPlayer<char>>(name, symbols[i]);
        }
        else if (type == PlayerType::AI)
        {
            players[i] = make_shared<VanishingMinimaxPlayer>(name, symbols[i]);
        }
        else
        {
            players[i] = make_shared<Player<char>>(name, symbols[i], PlayerType::HUMAN);
        }
    }

    return players;
}

optional<Move<char>> VanishingTicTacToeConsoleUI::get_human_move(const Player<char> &player)
{
    int row, col;

    cout << player.get_name() << " (" << player.get_symbol() << ")"
         << ", enter row and column (0-2): ";

    if (!(cin >> row >> col))
    {
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        return nullopt;
    }

    return Move<char>(row, col, player.get_symbol());
}

void run_vanishing_tic_tac_toe_game()
{
    auto board = make_shared<VanishingTicTacToeBoard>();
    auto ui = make_shared<VanishingTicTacToeConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
