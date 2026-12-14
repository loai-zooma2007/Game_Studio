#pragma once

#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "_5x5TicTacToe.h"
#include "4x4Tic-Tac-Toe.h"
#include "Dimond_Game.h"
#include "Misere_Game.h"
#include "Pyramid_TicTacToe.h"
#include "Word_TicTacToe.h"
#include "Numerical_Game.h"
#include "Vanishing_Game.h"
#include "Memory-Game.h"

using namespace std;

void display_menu()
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
        cout << "1. SUS Game\n";
        cout << "2. Four in a Row\n";
        cout << "3. 5x5 Tic-Tac-Toe\n";
        cout << "4. Word Tic-Tac-Toe\n";
        cout << "5. Misere Tic-Tac-Toe\n";
        cout << "6. Diamond Tic-Tac-Toe\n";
        cout << "7. 4x4 Tic-Tac-Toe\n";
        cout << "8. Pyramid Tic-Tac-Toe\n";
        cout << "9. Numerical Tic-Tac-Toe\n";
        cout << "A. Vanishing Tic-Tac-Toe\n";
        cout << "B. Memory Game\n";
        cout << "0. Exit\n";
        cout << "Choose Number: ";
        if (!(cin >> choose))
        {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Invalid input. Please enter a valid choice.\n";
            continue;
        }
        cout << "=================\n";
        switch (choose)
        {
        case '1':
            run_sus_game();
            break;
        case '2':
            run_four_in_row_game();
            break;
        case '3':
            run_5x5_tic_tac_toe_game();
            break;
        case '4':
            run_word_tic_tac_toe_game();
            break;
        case '5':
            run_misere_game_console();
            break;
        case '6':
            run_diamond_game_console();
            break;
        case '7':
            run_4x4_tic_tac_toe_game();
            break;
        case '8':
            run_pyramid_tic_tac_toe_game();
            break;
        case '9':
            run_numerical_game();
            break;
        case 'A':
            run_vanishing_tic_tac_toe_game();
            break;
        case 'B':
            run_memory_game();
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