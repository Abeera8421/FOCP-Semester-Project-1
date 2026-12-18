#include "ui.h"
#include "state.h"
#include "tickets.h"
#include "transactions.h"
#include "types.h"

#include <cstdlib>
#include <iostream>

using namespace std;

// ---------------- MENU & SHARED INPUT HELPER ----------------

void showMenu()
{
    cout << "\n\n";
    cout << CYAN << BOLD << "  +================================================================+\n";
    cout << "  |             TICKETCHAIN  |  NUST SEECS 2026 (BESE-26)          |\n";
    cout << "  +================================================================+\n" << RESET;
    cout << "\n";
    cout << CYAN << "    [ SETUP & PASSES ]\n" << RESET;
    cout << "      1.  Create Wallet\n";
    cout << "      2.  Display Wallets & Tickets\n";
    cout << "      3.  Create Event (PoA Organizer)\n";
    cout << "      7.  View Ticket QR Code\n";
    cout << "\n";
    cout << YELLOW << "    [ TRANSACTIONS & MINING ]\n" << RESET;
    cout << "      4.  Create Ticket Transaction (Mint / Resale / Gate Check-In)\n";
    cout << "      5.  View Mempool\n";
    cout << "      6.  Mine Block (Proof-of-Work)\n";
    cout << "\n";
    cout << GREEN << "    [ LEDGER, SECURITY & FILE ]\n" << RESET;
    cout << "      8.  Display Blockchain Explorer\n";
    cout << "      9.  Verify Blockchain\n";
    cout << "      10. Tamper Attack Demo\n";
    cout << "      11. 64-bit ARX Avalanche Demo\n";
    cout << "      12. Save Blockchain\n";
    cout << "\n";
    cout << RED << "      0.  Exit & Summary Report\n" << RESET;
    cout << "\n";
    cout << CYAN << "  +================================================================+\n" << RESET;
    cout << "\n";
}

// Reads multi-word text safely and replaces spaces with '_' for clean file saving
string readSafeText()
{
    string text;
    getline(cin >> ws, text);
    for (size_t i = 0; i < text.length(); i++)
    {
        if (text[i] == ' ')
            text[i] = '_';
    }
    return text;
}

// Clears the terminal screen across Windows and POSIX terminals
void clearConsole()
{
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H" << flush;
#endif
}

// Pauses so the user can read output before refreshing back to the menu
void pauseConsole()
{
#ifdef _WIN32
    cout << CYAN << "\n  Press any key to continue..." << RESET << flush;
    system("pause > nul");
#else
    if (cin.fail())
        cin.clear();
    if (cin.rdbuf()->in_avail() > 0)
        cin.ignore(10000, '\n');
    cout << CYAN << "\n  Press Enter to continue..." << RESET << flush;
    string line;
    getline(cin, line);
#endif
}

// ---------------- INTERACTIVE CLI WRAPPERS ----------------

void createWallet()
{
    string walletID;
    string ownerName;
    double balance = 0.0;
    int organizerChoice = 0;

    cout << "\n  Enter new Wallet ID (e.g., W1): ";
    cin >> walletID;

    cout << "  Enter Owner Name: ";
    ownerName = readSafeText();

    cout << "  Enter Starting Balance (PKR): ";
    if (!(cin >> balance))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Error: Invalid balance entered.\n" << RESET;
        return;
    }

    cout << "  Is this wallet an approved Event Organizer? (1 = Yes, 0 = No): ";
    if (!(cin >> organizerChoice))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Error: Invalid organizer choice entered.\n" << RESET;
        return;
    }
    cin.ignore(10000, '\n');

    Wallet created;
    string errMsg;
    if (createWalletCore(walletID, ownerName, balance, (organizerChoice == 1), created, errMsg))
    {
        cout << GREEN << "\n  Success! Wallet '" << created.walletID << "' created for "
             << created.ownerName << " ("
             << (created.isPoAOrganizer ? "Event Organizer" : "Student") << ").\n" << RESET;
    }
    else
    {
        cout << RED << "\n  Error: " << errMsg << "\n" << RESET;
    }
}

void createEvent()
{
    string organizerID;
    string eventName;
    double basePrice = 0.0;
    int totalSupply = 0;

    cout << "\n  Enter Organizer Wallet ID: ";
    cin >> organizerID;

    cout << "  Enter Event Name: ";
    eventName = readSafeText();

    cout << "  Enter Official Ticket Price (PKR): ";
    if (!(cin >> basePrice))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Error: Invalid ticket price entered.\n" << RESET;
        return;
    }

    cout << "  Enter Total Number of Seats: ";
    if (!(cin >> totalSupply))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Error: Invalid seat count entered.\n" << RESET;
        return;
    }
    cin.ignore(10000, '\n');

    Event created;
    string errMsg;
    if (createEventCore(organizerID, eventName, basePrice, totalSupply, created, errMsg))
    {
        cout << GREEN << "\n  Success! Event #" << created.eventID << " ('" << created.eventName
             << "') is now live at " << created.basePrice << " PKR per ticket.\n" << RESET;
    }
    else
    {
        cout << RED << "\n  " << errMsg << "\n" << RESET;
    }
}

void generateTicketQR()
{
    int ticketID = 0;
    cout << "\n  Enter Ticket ID to view QR Pass: ";
    if (!(cin >> ticketID))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Error: Invalid Ticket ID entered.\n" << RESET;
        return;
    }
    cin.ignore(10000, '\n');
    renderTicketQR(ticketID);
}

void createTransaction()
{
    int actionChoice = 0;
    cout << CYAN << "\n  What would you like to do?\n" << RESET
         << "    1. Issue New Ticket (Organizer to Student)\n"
         << "    2. Resell Ticket (Student to Student - Max 1.2x price)\n"
         << "    3. Scan Ticket at Venue Gate (One-Time Entry)\n\n"
         << "  Enter choice: ";
    if (!(cin >> actionChoice))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Invalid option selected.\n" << RESET;
        return;
    }

    string type;
    string sender;
    string receiver;
    int eventID = 0;
    int ticketID = 0;
    double amount = 0.0;
    double fee = 0.0;

    if (actionChoice == 1)
    {
        type = "MINT";
        cout << "  Enter Organizer Wallet ID: ";
        cin >> sender;
        cout << "  Enter Student Buyer Wallet ID: ";
        cin >> receiver;
        cout << "  Enter Event ID: ";
        cin >> eventID;
    }
    else if (actionChoice == 2)
    {
        type = "RESALE";
        cout << "  Enter Current Owner Wallet ID: ";
        cin >> sender;
        cout << "  Enter New Buyer Wallet ID: ";
        cin >> receiver;
        cout << "  Enter Ticket ID to resell: ";
        cin >> ticketID;
        cout << "  Enter Resale Price (PKR): ";
        cin >> amount;
    }
    else if (actionChoice == 3)
    {
        type     = "CHECKIN";
        receiver = "VENUE_GATE";
        cout << "  Enter Ticket Owner Wallet ID: ";
        cin >> sender;
        cout << "  Enter Ticket ID being scanned: ";
        cin >> ticketID;
    }
    else
    {
        cin.ignore(10000, '\n');
        cout << RED << "\n  Invalid option selected.\n" << RESET;
        return;
    }

    cout << "  Enter Miner Fee (PKR): ";
    if (!(cin >> fee))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "\n  Rejected: Invalid numeric value entered.\n" << RESET;
        return;
    }
    cin.ignore(10000, '\n');

    Transaction created;
    string errMsg;
    if (createTransactionCore(type, sender, receiver, eventID, ticketID, amount, fee, created, errMsg))
    {
        cout << GREEN << "\n  Approved! Transaction " << created.transactionID
             << " added to the waiting list (Mempool).\n" << RESET;
    }
    else
    {
        cout << RED << "\n  Rejected: " << errMsg << "\n" << RESET;
    }
}

void mineBlock()
{
    string minerID;
    cout << "\n  Enter Miner Wallet ID: ";
    cin >> minerID;
    cin.ignore(10000, '\n');

    MineResult res = mineBlockCore(minerID);
    if (res.success && res.block != nullptr)
    {
        cout << GREEN << BOLD << "\n  Success! Block #" << res.block->blockNumber << " has been mined!\n" << RESET
             << "  Block Hash: " << CYAN << res.block->currentHash << RESET
             << " | Nonce: " << res.block->nonce << "\n";
    }
    else
    {
        cout << RED << "\n  Error: " << res.error << "\n" << RESET;
    }
}
