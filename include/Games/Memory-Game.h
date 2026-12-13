#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

class MemoryBoard : public Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr char HIDE = '?';

public:
    MemoryBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
    vector<vector<char>> get_display_matrix() const override;
};

class MemoryMinimaxPlayer : public Player<char>
{
private:
    char opponent_symbol() const;
    int minimax(Board<char> &sim_board, int depth, bool is_maximizing) const;

public:
    MemoryMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class MemoryConsoleUI : public ConsoleUI<char>
{
public:
    MemoryConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_memory_game();
