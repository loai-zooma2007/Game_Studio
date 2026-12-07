#pragma once

#include "BoardGame_Framework.h"

using namespace bgf;
using namespace std;

class NumericalBoard : public Board<char>
{
private:
    bool used_number[10]{false};

public:
    NumericalBoard() : Board<char>(3, 3, ' ') {}
    bool update_board(const Move<char> &move) override
    {
        const int row = move.get_x();
        const int col = move.get_y();
        const char symbol = move.get_symbol();

        if (!in_bounds(row, col))
        {
            cout << "Out of Bounds\n";
            return false;
        }
        if (board[row][col] != ' ')
        {
            cout << "This cell taken\n";
            return false;
        }
        int num = symbol - '0';
        if (num < 1 || num > 9)
        {
            cout << "Invalid Number\n";
            return false;
        }
        else if (used_number[num])
        {
            cout << "Used Number\n";
            return false;
        }
        board[row][col] = symbol;
        used_number[num] = true;
        n_moves++;
        return true;
    }
    bool is_win(const Player<char> &player) const override
    {
        for (int i = 0; i < 3; i++)
        {
            if (board[i][0] != ' ' && board[i][1] != ' ' && board[i][2] != ' ' &&
                (board[i][0] - '0') + (board[i][1] - '0') + (board[i][2] - '0') == 15)
                return true;
        }
        for (int j = 0; j < 3; j++)
        {
            if (board[0][j] != ' ' && board[1][j] != ' ' && board[2][j] != ' ' &&
                (board[0][j] - '0') + (board[1][j] - '0') + (board[2][j] - '0') == 15)
                return true;
        }

        if (board[0][0] != ' ' && board[1][1] != ' ' && board[2][2] != ' ' &&
            (board[0][0] - '0') + (board[1][1] - '0') + (board[2][2] - '0') == 15)
            return true;

        if (board[0][2] != ' ' && board[1][1] != ' ' && board[2][0] != ' ' &&
            (board[0][2] - '0') + (board[1][1] - '0') + (board[2][0] - '0') == 15)
            return true;

        return false;
    }
    bool is_draw(const Player<char> &player) const override
    {
        return n_moves == 9 && !is_win(player);
    }
    vector<Move<char>> get_valid_moves(char symbol) const override
    {
        vector<Move<char>> moves;
        for (int i = 0; i < 3; i++)
        {
            for (int j = 0; j < 3; j++)
            {
                if (board[i][j] == ' ')
                {
                    for (int n = 1; n <= 9; n++)
                    {
                        if (!used_number[n])
                        {
                            if (symbol == 'O' && n % 2 != 0)
                                moves.emplace_back(i, j, (char)('0' + n));
                            else if (symbol == 'E' && n % 2 == 0)
                                moves.emplace_back(i, j, (char)('0' + n));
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
        auto p1 = make_shared<Player<char>>("Player 1 (Odd)", 'O', PlayerType::HUMAN);
        auto p2 = make_shared<Player<char>>("Player 2 (Even)", 'E', PlayerType::HUMAN);
        return {p1, p2};
    }
    optional<Move<char>> get_human_move(const Player<char> &player) override
    {
        int Row, col;
        char num;

        cout << "\n"
             << player.get_name() << "\n"
             << "Enter row (0 : 2), col (0 : 2) number: ";
        if (!(cin >> Row >> col))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;
        }

        if (player.get_symbol() == 'O')
            cout << "Place odd number(1, 3, 5, 7, 9): ";
        else
            cout << "Place even number(2, 4, 6, 8): ";

        cin >> num;
        cout << "===============================\n";

        bool is_odd = (num - '0') % 2;
        if (player.get_symbol() == 'O' && !is_odd)
        {
            cout << "Player 1 must Choose odd number!!";
            return nullopt;
        }
        else if (player.get_symbol() == 'E' && is_odd)
        {
            cout << "Player 2 must Choose even number";
            return nullopt;
        }
        return Move<char>(Row, col, num);
    }
};

inline void run_numerical_game()
{
    auto board = make_shared<NumericalBoard>();
    auto ui = make_shared<NumericalConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
