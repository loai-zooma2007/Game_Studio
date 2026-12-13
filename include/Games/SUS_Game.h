#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

// SUS: 3x3 board. Player 1 always places 'S', player 2 always places 'U'.
// A player scores a point for every S-U-S line their move completes.
// The game ends when the board is full; the player with more points wins.
class SUSBoard : public Board<char>
{
private:
    static constexpr char BLANK = ' ';
    int score_s = 0; // sequences completed by the player who places 'S'
    int score_u = 0; // sequences completed by the player who places 'U'

    int count_sus_through(int x, int y) const;
    bool is_full() const;

public:
    SUSBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_lose(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

    int get_score(char symbol) const;
};

class SUSMinimaxPlayer : public Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(Board<char> &sim_board, int depth, bool is_maximizing) const;

public:
    SUSMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class SUSConsoleUI : public ConsoleUI<char>
{
public:
    SUSConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_sus_game();
