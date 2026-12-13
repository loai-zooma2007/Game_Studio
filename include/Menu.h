#pragma once

#include "Numerical_Game.h"
#include "Vanishing_Game.h"

using namespace std;

inline void display_menu()
{
    char choose;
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
        cout << "2. Vanishing Tic-Tac-Toe\n";
        cout << "0. Exit\n";
        cout << "Choose Number: ";
        cin >> choose;
        cout << "=================\n";
        switch (choose)
        {
        case '1':
            run_numerical_game();
            break;
        case '2':
            run_vanishing_tic_tac_toe_game();
            break;
        case '0':
            exit = true;
            cout << "Exiting the game. Goodbye!\n";
            break;
        default:
            cout << "Wrong Choice!!\n";
        }

        if (!exit)
        {
            cout << "\n=================\n";
            cout << "do you want to play again? (y/n): ";
            char again;
            cin >> again;
            if (again == 'n' || again == 'N')
            {
                exit = true;
                cout << "Exiting the game. Goodbye!\n";
            }
        }
    }
}