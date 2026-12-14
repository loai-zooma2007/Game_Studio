#include "Numerical_Game.h"
#include <algorithm>
#include <iostream>
#include <limits>

using namespace bgf;
using namespace std;

// ==================== NumericalBoard ====================

NumericalBoard::NumericalBoard() : Board<char>(3, 3, ' ')
{
}

bool NumericalBoard::has_sum_15() const
{
    auto line = [&](int r1, int c1, int r2, int c2, int r3, int c3)
    {
        return board[r1][c1] != ' ' && board[r2][c2] != ' ' && board[r3][c3] != ' ' &&
               (board[r1][c1] - '0') + (board[r2][c2] - '0') + (board[r3][c3] - '0') == 15;
    };

    for (int i = 0; i < 3; i++)
    {
        if (line(i, 0, i, 1, i, 2) || line(0, i, 1, i, 2, i))
            return true;
    }
    return line(0, 0, 1, 1, 2, 2) || line(0, 2, 1, 1, 2, 0);
}

bool NumericalBoard::update_board(const Move<char> &move)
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

    // Odd numbers belong to Player 1 ('O'), even numbers to Player 2 ('E').
    if (has_sum_15())
        winner = (num % 2 != 0) ? 'O' : 'E';
    return true;
}

bool NumericalBoard::undo_move(const Move<char> &move)
{
    const int row = move.get_x();
    const int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] == ' ')
    {
        return false;
    }

    // Undo happens in reverse order, so only the last move can have created the win.
    used_number[board[row][col] - '0'] = false;
    board[row][col] = ' ';
    n_moves--;
    winner = ' ';
    return true;
}

bool NumericalBoard::is_win(const Player<char> &player) const
{
    return winner != ' ' && winner == player.get_symbol();
}

bool NumericalBoard::is_draw(const Player<char> &player) const
{
    return n_moves == 9 && winner == ' ';
}

unique_ptr<Board<char>> NumericalBoard::clone() const
{
    return make_unique<NumericalBoard>(*this);
}

vector<Move<char>> NumericalBoard::get_valid_moves(char symbol) const
{
    vector<Move<char>> moves;
    if (winner != ' ')
        return moves;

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

bool NumericalBoard::is_number_used(int number) const
{
    return number >= 1 && number <= 9 && used_number[number];
}

// ==================== NumericalMinimaxPlayer ====================

NumericalMinimaxPlayer::NumericalMinimaxPlayer(string name, char symbol)
    : Player<char>(move(name), symbol, PlayerType::AI)
{
}

char NumericalMinimaxPlayer::opponent_symbol() const
{
    return (this->symbol == 'O') ? 'E' : 'O';
}

int NumericalMinimaxPlayer::minimax(Board<char> &sim_board, int depth, bool is_maximizing,
                                    int alpha, int beta) const
{
    Player<char> self_probe(this->name, this->symbol, PlayerType::AI);
    Player<char> opp_probe("Opponent", opponent_symbol(), PlayerType::HUMAN);

    if (sim_board.is_win(self_probe))
        return 10 - depth;
    if (sim_board.is_win(opp_probe))
        return depth - 10;
    if (sim_board.is_draw(self_probe))
        return 0;

    char mover = is_maximizing ? this->symbol : opponent_symbol();
    vector<Move<char>> moves = sim_board.get_valid_moves(mover);
    if (moves.empty())
        return 0;

    // A move that wins at once is always the best one: take it without searching further.
    Player<char> mover_probe("Mover", mover, PlayerType::HUMAN);
    for (const auto &move : moves)
    {
        sim_board.update_board(move);
        bool wins = sim_board.is_win(mover_probe);
        sim_board.undo_move(move);
        if (wins)
            return is_maximizing ? 9 - depth : depth - 9;
    }

    int best_score = is_maximizing ? numeric_limits<int>::min() : numeric_limits<int>::max();
    for (const auto &move : moves)
    {
        sim_board.update_board(move);
        int score = minimax(sim_board, depth + 1, !is_maximizing, alpha, beta);
        sim_board.undo_move(move);

        if (is_maximizing)
        {
            best_score = max(best_score, score);
            alpha = max(alpha, best_score);
        }
        else
        {
            best_score = min(best_score, score);
            beta = min(beta, best_score);
        }
        if (alpha >= beta)
            break;
    }
    return best_score;
}

optional<Move<char>> NumericalMinimaxPlayer::choose_move()
{
    const Board<char> *board = this->get_board_ptr();
    if (!board)
        return nullopt;

    unique_ptr<Board<char>> sim_board = board->clone();
    if (!sim_board)
        return nullopt;

    vector<Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty())
        return nullopt;

    int best_score = numeric_limits<int>::min();
    optional<Move<char>> best_move = nullopt;

    for (const auto &move : candidates)
    {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false, numeric_limits<int>::min(), numeric_limits<int>::max());
        sim_board->undo_move(move);

        if (score > best_score)
        {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== NumericalConsoleUI ====================

NumericalConsoleUI::NumericalConsoleUI() : ConsoleUI<char>(3)
{
}

array<shared_ptr<Player<char>>, 2> NumericalConsoleUI::setup_players()
{
    auto create_player = [this](const string &label, char symbol) -> shared_ptr<Player<char>>
    {
        string name = prompt_player_name(label);
        PlayerType type = prompt_player_type(label);

        switch (type)
        {
        case PlayerType::RANDOM:
            return make_shared<RandomPlayer<char>>(name, symbol);
        case PlayerType::AI:
            return make_shared<NumericalMinimaxPlayer>(name, symbol);
        case PlayerType::HUMAN:
        default:
            return make_shared<Player<char>>(name, symbol, PlayerType::HUMAN);
        }
    };

    return {
        create_player("Player 1 (Odd)", 'O'),
        create_player("Player 2 (Even)", 'E')};
}

optional<Move<char>> NumericalConsoleUI::get_human_move(const Player<char> &player)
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

void run_numerical_game()
{
    auto board = make_shared<NumericalBoard>();
    auto ui = make_shared<NumericalConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}
