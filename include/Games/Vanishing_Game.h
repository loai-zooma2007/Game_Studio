#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <deque>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

// Vanishing Tic-Tac-Toe: normal 3x3 Tic-Tac-Toe, but only the last 3 marks of each player stay
// on the board: when a player places a 4th mark, their oldest one vanishes. The game never ends
// in a draw; the first player to get three in a row wins.
class VanishingTicTacToeBoard : public Board<char>
{
private:
    // What one move changed, so it can be undone exactly.
    struct AppliedMove
    {
        int row, col;
        bool removed;       // did an old mark vanish after this move?
        int removed_row, removed_col;
        char removed_symbol;
        char previous_winner;
    };

    deque<pair<int, int>> moveHistory;
    vector<AppliedMove> undo_stack;
    char winningSymbol = ' ';

    bool has_winning_line(const vector<vector<char>> &state, char symbol) const;

public:
    VanishingTicTacToeBoard();

    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    bool would_win_after_move(int row, int col, char symbol) const;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class VanishingMinimaxPlayer : public Player<char>
{
private:
    static constexpr int MAX_DEPTH = 8;

    char opponent_symbol() const;
    int evaluate(const Board<char> &sim_board) const;
    int minimax(Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    VanishingMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class VanishingTicTacToeConsoleUI : public ConsoleUI<char>
{
public:
    VanishingTicTacToeConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_vanishing_tic_tac_toe_game();
