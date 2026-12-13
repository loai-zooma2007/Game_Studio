#pragma once
#include "BoardGame_Framework.h"

using namespace bgf;
using namespace std;

class _5x5TicTacToi : public Board<char>
{
private:
public:
    _5x5TicTacToi();
    bool update_board(const Move<char> &move) override;
    bool is_win(const Player<char> &player) const override;
    bool is_draw(const Player<char> &player) const override;
    vector<Move<char>> get_valid_moves(char symbol) const override;
};
