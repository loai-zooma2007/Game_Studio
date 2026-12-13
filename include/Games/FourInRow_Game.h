#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

// Four-in-a-row: 6 rows x 7 columns (row 0 is the top, row 5 is the bottom).
// A mark falls to the lowest empty square of the chosen column.
// The first player to get four marks in a row (horizontal, vertical, diagonal) wins.
class FourInRowBoard : public Board<char>
{
private:
    static constexpr char BLANK = ' ';

    bool has_four(char symbol) const;

public:
    FourInRowBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class FourInRowMinimaxPlayer : public Player<char>
{
private:
    static constexpr int MAX_DEPTH = 4;
    static constexpr int WIN_SCORE = 100000;
    static constexpr int INF = 1000000;

    char opponent_symbol() const;
    int evaluate(const Board<char> &sim_board) const;
    int minimax(Board<char> &sim_board, int depth, bool is_maximizing, int alpha, int beta) const;

public:
    FourInRowMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class FourInRowConsoleUI : public ConsoleUI<char>
{
public:
    FourInRowConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_four_in_row_game();
