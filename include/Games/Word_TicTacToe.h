#pragma once

#include "BoardGame_Framework.h"
#include <random>
#include <string>
#include <vector>

using namespace bgf;
using namespace std;

// Word Tic-Tac-Toe: 3x3 board. Players take turns placing ONE letter (A-Z) in an empty
// square. The first player to complete a valid three-letter word (from Assets/text/dic.txt)
// horizontally, vertically or diagonally wins. A full board without a word is a draw.
class WordBoard : public Board<char>
{
private:
    static constexpr char BLANK = ' ';
    static constexpr bool ALLOW_REVERSED = true;

    bool line_is_word(int r, int c, int dr, int dc) const;

public:
    WordBoard();
    bool update_board(const Move<char> &move) override;
    bool undo_move(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;

    unique_ptr<Board<char>> clone() const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;

    bool would_form_word(int x, int y, char letter) const;
    bool can_win_now() const;

    // False when dic.txt could not be found.
    static bool dictionary_loaded();
};

class WordMinimaxPlayer : public Player<char>
{
private:
    static constexpr int EXACT_EMPTIES = 5;  // search to the end of the game from here
    static constexpr int NODE_LIMIT = 60000; // safety limit for the exact search
    mutable mt19937 rng{random_device{}()};

    int minimax(WordBoard &sim_board, int depth, bool is_maximizing, int alpha, int beta, int &nodes) const;

public:
    WordMinimaxPlayer(string name, char symbol);

    optional<Move<char>> choose_move() override;
};

class WordConsoleUI : public ConsoleUI<char>
{
public:
    WordConsoleUI();

    array<shared_ptr<Player<char>>, 2> setup_players() override;
    optional<Move<char>> get_human_move(const Player<char> &player) override;
};

void run_word_tic_tac_toe_game();
