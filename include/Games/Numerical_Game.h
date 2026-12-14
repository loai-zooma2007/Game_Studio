#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

// Numerical Tic-Tac-Toe: Player 1 ('O') places odd numbers, Player 2 ('E') places even numbers;
// each number 1-9 can be used once. The first player to make a row, column or diagonal
// that adds up to 15 wins. A full board without a sum of 15 is a draw.
class NumericalBoard : public Board<char>
{
private:
    bool used_number[10]{false};
    char winner = ' '; // 'O' or 'E' once a line adds up to 15

    bool has_sum_15() const;

public:
    NumericalBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

    bool is_number_used(int number) const;
};

class NumericalMinimaxPlayer : public Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    NumericalMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class NumericalConsoleUI : public ConsoleUI<char>
{
public:
    NumericalConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_numerical_game();
