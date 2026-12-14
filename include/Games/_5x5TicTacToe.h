#pragma once
#include "BoardGame_Framework.h"

using namespace bgf;
using namespace std;

// 5x5 Tic-Tac-Toe: players alternate until only one square is empty (24 moves, 12 each).
// Every three-in-a-row (horizontal, vertical, diagonal) scores one point for its owner;
// four in a row counts as two sequences, and so on. The player with more sequences wins.
class _5x5Board : public Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr int TOTAL_MOVES = 24;
    int score_x = 0;
    int score_o = 0;

public:
    _5x5Board();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_lose(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

    bool is_over() const;
    int get_score(char symbol) const;
    // Sequences of three that would contain (x, y) if it held `symbol`.
    int gain_at(int x, int y, char symbol) const;
    // Most sequences `symbol` can complete with a single move.
    int best_gain(char symbol) const;
};

class _5x5_AI_Player : public Player<char>
{
private:
    char opponent_symbol() const;
    int evaluate(const _5x5Board &sim_board, bool is_maximizing) const;
    int minimax(_5x5Board &sim_board, int depth, int depth_limit, bool is_maximizing,
                int alpha, int beta) const;

public:
    _5x5_AI_Player(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class _5x5ConsoleUI : public ConsoleUI<char>
{
public:
    _5x5ConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_5x5_tic_tac_toe_game();