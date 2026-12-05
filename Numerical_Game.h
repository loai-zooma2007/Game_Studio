#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <iostream>

using namespace bgf;
using namespace std;

class NumericalBoard : public bgf::Board<char>
{
private:
    bool used_number[10];

public:
    NumericalBoard() : Board<char>(3, 3, '0')
    {
        for (int i = 0; i < 10; i++)
        {
            used_number[i] = false;
        }
    }
    bool update_board(const Move<char> &move) override
    {
        if (!in_bounds(move.get_x(), move.get_y()))
        {
            cout << "Out of Bounds\n";
            return false;
        }
        if (board[move.get_x()][move.get_y()] != '0')
        {
            cout << "This cell taken\n";
            return false;
        }
        int num = move.get_symbol() - '0';
        if (num < 1 || num > 9 || used_number[num])
        {
            cout << "Invalid\n";
            return false;
        }
        char sym = move.get_symbol();
        bool is_odd = (num % 2 != 0);
        board[move.get_x()][move.get_y()] = sym;
        used_number[num] = true;
        n_moves++;
        return true;
    }
    bool is_win(const Player<char> &player) const override
    {
        for (int i = 0; i < 3; i++)
        {
            if (board[i][0] != '0' && board[i][1] != '0' && board[i][2] != '0' &&
                (board[i][0] - '0') + (board[i][1] - '0') + (board[i][2] - '0') == 15)
                return true;
        }
        for (int j = 0; j < 3; j++)
        {
            if (board[0][j] != '0' && board[1][j] != '0' && board[2][j] != '0' &&
                (board[0][j] - '0') + (board[1][j] - '0') + (board[2][j] - '0') == 15)
                return true;
        }

        if (board[0][0] != '0' && board[1][1] != '0' && board[2][2] != '0' &&
            (board[0][0] - '0') + (board[1][1] - '0') + (board[2][2] - '0') == 15)
            return true;

        if (board[0][2] != '0' && board[1][1] != '0' && board[2][0] != '0' &&
            (board[0][2] - '0') + (board[1][1] - '0') + (board[2][0] - '0') == 15)
            return true;

        return false;
    }
    bool is_draw(const Player<char> &player) const override
    {
        return n_moves == 9;
    }
    vector<Move<char>> get_valid_moves(char symbol) const override
    {
        vector<Move<char>> moves;
        for (int i = 0; i < 3; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                if (board[i][j] == '0')
                {
                    for (int n = 1; n <= 9; n++)
                    {
                        if (!used_number[n])
                        {
                            if (symbol == 'O' && n % 2 != 0) moves.push_back(Move<char>(i, j, (char)('0' + n)));
                            if (symbol == 'E' && n % 2 == 0) moves.push_back(Move<char>(i, j, (char)('0' + n)));
                        }
                    }
                }
            }
        }
        return moves;
    }
};

class NumericalConsoleUI : public ConsoleUI<char>
{
public:
    NumericalConsoleUI() : ConsoleUI<char>(3) {}
    array<shared_ptr<Player<char>>, 2> setup_players() override
    {
        auto p1 = make_shared<Player<char>>("Player 1 (odd)", 'O', PlayerType::HUMAN);
        auto p2 = make_shared<Player<char>>("Player 2 (even)", 'E', PlayerType::HUMAN);
        return {p1, p2};
    }
    optional<Move<char>> get_human_move(const Player<char> &player) override
    {
        int x, y, num;

        cout << "\n"
             << player.get_name() << " turn\n";
        if (player.get_symbol() == 'O')
            cout << "Place odd number(1, 3, 5, 7, 9)\n";
        else
            cout << "Place even number(2, 4, 6, 8)\n";
        cout << "Enter row (0 : 2), col (0 : 2) number: ";
        cin >> x >> y >> num;

        bool is_odd = (num % 2 != 0);
        if (player.get_symbol() == 'O' && !is_odd)
        {
            cout << "Error player 1 must Choose odd";
            return nullopt;
        }
        if (player.get_symbol() == 'E' && is_odd)
        {
            cout << "Error player 2 must Choose even";
            return nullopt;
        }
        char num_char = (char)('0' + num);
        return Move<char>(x, y, num_char);
    }
};
