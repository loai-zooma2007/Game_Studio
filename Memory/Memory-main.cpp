#include "Memory-Game.h"

using namespace std;
using namespace bgf;

int main()
{
    int choose;

    while (true)
    {
        cout << "\n=================\n";
        cout << "=== Game Menu ===\n";
        cout << "=================\n";
        cout << "1. Memory Tic-Tac-Toe\n";
        cout << "2. Exit\n";
        cout << "Choose Number: ";
        cin >> choose;
        if (choose == 1)
        {
            auto board = make_shared<MemoryBoard>();
            auto ui = make_shared<MemoryConsoleUI>();
            auto players = ui->setup_players();
            GameEngine<char> game(board, players, ui);
            game.run();
        }
        else if (choose == 2)
        {
            break;
        }
        else
        {
            cout << "Wrong Choice\n";
        }
    }

    return 0;
}