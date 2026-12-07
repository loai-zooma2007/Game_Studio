#pragma once
#include "BoardGame_Framework.h"
#include <queue>

using namespace bgf;
using namespace std;

class VanishingTicTacToeBoard : public Board<char>
{
private:
    queue<pair<int, int>> moveHistory;
    char winningSymbol = ' ';

    bool has_winning_line(const vector<vector<char>> &state, char symbol) const
    {
        for (int i = 0; i < 3; ++i)
        {
            if (state[i][0] == symbol && state[i][1] == symbol &&
                state[i][2] == symbol)
            {
                return true;
            }

            if (state[0][i] == symbol && state[1][i] == symbol &&
                state[2][i] == symbol)
            {
                return true;
            }
        }

        if (state[0][0] == symbol && state[1][1] == symbol &&
            state[2][2] == symbol)
        {
            return true;
        }

        if (state[0][2] == symbol && state[1][1] == symbol &&
            state[2][0] == symbol)
        {
            return true;
        }

        return false;
    }

public:
    VanishingTicTacToeBoard() : Board<char>(3, 3, ' ') {}

    bool update_board(const Move<char> &move) override
    {
        const int row = move.get_x();
        const int col = move.get_y();
        const char symbol = move.get_symbol();

        if (!in_bounds(row, col) || board[row][col] != ' ' ||
            (symbol != 'X' && symbol != 'O'))
        {
            return false;
        }

        board[row][col] = symbol;
        moveHistory.push({row, col});
        ++n_moves;

        if (has_winning_line(board, symbol))
        {
            winningSymbol = symbol;
            return true;
        }

        if (moveHistory.size() > 6)
        {
            const auto oldestMove = moveHistory.front();
            moveHistory.pop();
            board[oldestMove.first][oldestMove.second] = ' ';
        }

        return true;
    }

    bool is_win(const Player<char> &player) const override
    {
        return winningSymbol == player.get_symbol();
    }

    bool is_draw(const Player<char> &player) const override
    {
        return false;
    }

    bool would_win_after_move(int row, int col, char symbol) const
    {
        if (!in_bounds(row, col) || board[row][col] != ' ')
        {
            return false;
        }

        auto simulatedBoard = board;
        simulatedBoard[row][col] = symbol;
        return has_winning_line(simulatedBoard, symbol);
    }

    vector<Move<char>> get_valid_moves(char symbol) const override
    {
        vector<Move<char>> moves;

        for (int row = 0; row < rows; ++row)
        {
            for (int col = 0; col < columns; ++col)
            {
                if (board[row][col] == ' ')
                {
                    moves.emplace_back(row, col, symbol);
                }
            }
        }

        return moves;
    }
};

class VanishingTicTacToeConsoleUI : public ConsoleUI<char>
{
private:
    PlayerType prompt_vanishing_player_type(const string &label)
    {
        int choice;
        cout << "Choose " << label << " type:\n"
             << "1. Human\n"
             << "2. Random Computer\n> ";

        while (!(cin >> choice) || choice < 1 || choice > 2)
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid choice. Enter 1 or 2: ";
        }
        cout << "==============================\n";

        return (choice == 2) ? PlayerType::RANDOM : PlayerType::HUMAN;
    }

public:
    VanishingTicTacToeConsoleUI() : ConsoleUI<char>(3) {}

    array<shared_ptr<Player<char>>, 2> setup_players() override
    {
        array<shared_ptr<Player<char>>, 2> players;
        const array<char, 2> symbols = {'X', 'O'};

        for (int i = 0; i < 2; ++i)
        {
            const string label = (i == 0) ? "Player 1" : "Player 2";
            const string name = prompt_player_name(label);
            const PlayerType type = prompt_vanishing_player_type(label);

            if (type == PlayerType::RANDOM)
            {
                players[i] = make_shared<RandomPlayer<char>>(
                    name, symbols[i]);
            }
            else
            {
                players[i] = make_shared<Player<char>>(
                    name, symbols[i], PlayerType::HUMAN);
            }
        }

        return players;
    }

    optional<Move<char>>
    get_human_move(const Player<char> &player) override
    {
        int row, col;

        cout << player.get_name() << " (" << player.get_symbol() << ")"
             << ", enter row and column (0-2): ";

        if (!(cin >> row >> col))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return nullopt;
        }

        return Move<char>(row, col, player.get_symbol());
    }
};

inline void run_vanishing_tic_tac_toe_game()
{
    auto board = make_shared<VanishingTicTacToeBoard>();
    auto ui = make_shared<VanishingTicTacToeConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}