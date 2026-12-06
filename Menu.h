#pragma once

#include "Numerical_Game.h"

using namespace std;
using namespace bgf;

void run_numerical_game()
{
    auto board = make_shared<NumericalBoard>();
    auto ui = make_shared<NumericalConsoleUI>();
    auto players = ui->setup_players();
    GameEngine<char> game(board, players, ui);
    game.run();
}

void display_menu()
{
    int choose;
    bool exit = false;
    cout << "\n========================\n";
    cout << "=== wellcome to NEXO ===\n";
    cout << "========================\n";

    while (!exit)
    {
        cout << "\n=================\n";
        cout << "=== Game Menu ===\n";
        cout << "=================\n";
        cout << "1. Numerical Tic-Tac-Toe\n";
        cout << "0. Exit\n";
        cout << "Choose Number: ";
        cin >> choose;
        cout << "=================\n";
        if (choose == 1)
        {
            run_numerical_game();
        }
        else if (choose == 0)
        {
            exit = true;
        }
        else
        {
            cout << "Wrong Choice!!\n";
        }

        cout << "\n=================\n";
        cout << "do you want to play again? (y/n): ";
        char again;
        cin >> again;
        if (again == 'n' || again == 'N')
        {
            exit = true;
        }
    }
}