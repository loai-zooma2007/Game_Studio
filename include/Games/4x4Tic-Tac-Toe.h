#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

class fourXfourBoard : public Board<char>
{
private:
    static constexpr char BLANK = ' ';
    bool count_line(int x, int y, int dx, int dy, char s, int need) const;

public:
    fourXfourBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};

class fourXfourMinimaxPlayer : public Player<char>
{
private:
    static constexpr int MAX_DEPTH = 6;

    char opponent_symbol() const;
    int minimax(Board<char> &sim, int depth, int alpha, int beta, bool maximizing,
                const Player<char> &self, const Player<char> &opp) const;

public:
    fourXfourMinimaxPlayer(string name, char symbol);
    optional<Move<char>> choose_move() override;
};

class fourXfourConsoleUI : public ConsoleUI<char>
{
public:
    fourXfourConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_4x4_tic_tac_toe_game();