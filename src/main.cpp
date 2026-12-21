#include "blockchain.h"
#include "crypto.h"
#include "persistence.h"
#include "server.h"
#include "tickets.h"
#include "transactions.h"
#include "types.h"
#include "ui.h"

#include <cstdlib>
#include <cstring>
#include <iostream>

using namespace std;

// ---------------- MAIN FUNCTION ----------------

int main(int argc, char* argv[])
{
    initGenesisBlock();
    loadData();
    
    // Server mode handling

    bool serverMode = false;
    int port = 8080;

    if (const char* envPort = getenv("PORT"))
    {
        int parsed = atoi(envPort);
        if (parsed > 0 && parsed <= 65535)
            port = parsed;
    }

    for (int i = 1; i < argc; i++)
    {
        if (strcmp(argv[i], "--server") == 0)
        {
            serverMode = true;
            if (i + 1 < argc)
            {
                int parsed = atoi(argv[i + 1]);
                if (parsed > 0 && parsed <= 65535)
                {
                    port = parsed;
                    i++;
                }
            }
        }
    }

    if (serverMode)
    {
        startServer(port);
        freeBlockchain();
        return 0;
    }

    int choice;

    do
    {
        showMenu();
        cout << BOLD << "  Enter your choice: " << RESET;
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            clearConsole();
            cout << RED << "\n  Invalid input! Please enter a number from the menu.\n" << RESET;
            pauseConsole();
            clearConsole();
            continue;
        }
        cin.ignore(10000, '\n');
        clearConsole();

        switch (choice)
        {
            case 1:  createWallet(); break;
            case 2:  displayWalletsAndTickets(); break;
            case 3:  createEvent(); break;
            case 4:  createTransaction(); break;
            case 5:  displayMempool(); break;
            case 6:  mineBlock(); break;
            case 7:  generateTicketQR(); break;
            case 8:  displayBlockchain(); break;
            case 9:  verifyBlockchain(); break;
            case 10: tamperDemo(); break;
            case 11: avalancheDemo(); break;
            case 12: saveBlockchain(); break;
            case 13: manualTamperBlock(); break;
            case 14: restoreTamperedBlock(); break;
            case 15: loadBlockchain(); break;
            case 0:
                saveBlockchain();
                displaySummaryReport();
                freeBlockchain();
                cout << CYAN << "\n  Exiting TicketChain System...\n\n" << RESET;
                break;
            default:
                cout << RED << "\n  Invalid choice! Please select a valid option.\n" << RESET;
        }

        if (choice != 0)
        {
            pauseConsole();
            clearConsole();
        }

    } while (choice != 0);

    return 0;
}
