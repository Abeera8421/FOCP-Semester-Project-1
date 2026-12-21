#include "ui.h"
#include "state.h"
#include "tickets.h"
#include "transactions.h"
#include "types.h"

#include <cstdlib>
#include <iostream>

using namespace std;

// Extra ANSI colors for the ENTRYX menu theme
static const string ORANGE = "\033[38;5;208m";
static const string WHITE  = "\033[97m";
static const string DIM    = "\033[90m";

// Resets cin error flags and discards invalid input from the buffer
static void clearBadInput()
{
    cin.clear();
    cin.ignore(10000, '\n');
}

// ---------------- MENU & CONSOLE HELPERS ----------------

// Displays the ENTRYX ASCII banner and grouped terminal menu
void showMenu()
{
    cout << "\n";
    cout << RED << BOLD;
    cout << "    ███████╗ ███╗   ██╗ ████████╗ ██████╗  ██╗   ██╗ ██╗  ██╗\n";
    cout << "    ██╔════╝ ████╗  ██║ ╚══██╔══╝ ██╔══██╗ ╚██╗ ██╔╝ ╚██╗██╔╝\n";
    cout << ORANGE << BOLD;
    cout << "    █████╗   ██╔██╗ ██║    ██║    ██████╔╝  ╚████╔╝   ╚███╔╝ \n";
    cout << "    ██╔══╝   ██║╚██╗██║    ██║    ██╔══██╗   ╚██╔╝    ██╔██╗ \n";
    cout << YELLOW << BOLD;
    cout << "    ███████╗ ██║ ╚████║    ██║    ██║  ██║    ██║    ██╔╝ ██╗\n";
    cout << "    ╚══════╝ ╚═╝  ╚═══╝    ╚═╝    ╚═╝  ╚═╝    ╚═╝    ╚═╝  ╚═╝\n\n" << RESET;

        cout << ORANGE << BOLD << "  +====================================================================+\n"
         << "  |   " << WHITE << BOLD << "ENTRYX  |  BLOCKCHAIN EVENT TICKETING  |  NUST SEECS (BESE-26)" << ORANGE << "   |\n"
         << "  +====================================================================+\n\n" << RESET;

    cout << CYAN << BOLD << "    [ 01 // SETUP & DIGITAL PASSES ]\n\n" << RESET
         << WHITE << "      1.  " << RESET << "Create Wallet " << DIM << "(Student / PoA Organizer)\n" << RESET
         << WHITE << "      2.  " << RESET << "Display Wallets, Events & Tickets\n"
         << WHITE << "      3.  " << RESET << "Create Event " << DIM << "(PoA Organizer Only)\n" << RESET
         << WHITE << "      7.  " << RESET << "View Ticket QR Pass " << DIM << "(64-Bit ARX Seal)\n\n" << RESET;

    cout << ORANGE << BOLD << "    [ 02 // TRANSACTIONS & PROOF-OF-WORK MINING ]\n\n" << RESET
         << WHITE << "      4.  " << RESET << "Create Ticket Transaction " << DIM << "(Mint / 1.2x Resale / Gate Check-In)\n" << RESET
         << WHITE << "      5.  " << RESET << "View Waiting List " << DIM << "(Mempool)\n" << RESET
         << WHITE << "      6.  " << RESET << "Mine Block " << DIM << "(Priority Fee Sort + PoW)\n\n" << RESET;

    cout << GREEN << BOLD << "    [ 03 // LEDGER AUDITING, TAMPER & PERSISTENCE ]\n\n" << RESET
         << WHITE << "      8.  " << RESET << "Display Blockchain Explorer\n"
         << WHITE << "      9.  " << RESET << "Verify Blockchain Integrity " << DIM << "(6-Point Audit)\n" << RESET
         << WHITE << "      10. " << RESET << "Tamper Attack Demo " << DIM << "(Auto Simulation)\n" << RESET
         << WHITE << "      11. " << RESET << "64-Bit ARX Avalanche Demo\n"
         << WHITE << "      12. " << RESET << "Save Blockchain to Disk\n"
         << WHITE << "      13. " << RESET << "Manual Tamper Block\n"
         << WHITE << "      14. " << RESET << "Restore Tampered Block\n"
         << WHITE << "      15. " << RESET << "Load Blockchain from Disk\n"
         << RED << BOLD << "      0.  Exit & Session Summary Report\n\n" << RESET
         << ORANGE << BOLD << "  +==================================================================+\n\n" << RESET;
}

// Reads multi-word console input and replaces spaces with '_' for clean file I/O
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

// Clears the terminal screen across Windows and macOS/Linux
void clearConsole()
{
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H" << flush;
#endif
}

// Waits for user confirmation before returning to the main menu
void pauseConsole()
{
#ifdef _WIN32
    cout << ORANGE << "\n  Press any key to continue..." << RESET << flush;
    system("pause > nul");
#else
    if (cin.fail())
        cin.clear();
    if (cin.rdbuf()->in_avail() > 0)
        cin.ignore(10000, '\n');
    cout << ORANGE << "\n  Press Enter to continue..." << RESET << flush;
    string line;
    getline(cin, line);
#endif
}

// ---------------- INTERACTIVE CLI WRAPPERS ----------------

// Option 1: Prompts for wallet details and calls createWalletCore()
void createWallet()
{
    string walletID, ownerName;
    double balance = 0.0;
    int orgChoice = 0;

    cout << "\n  Enter new Wallet ID (e.g., W1): ";
    cin >> walletID;
    cout << "  Enter Owner Name: ";
    ownerName = readSafeText();

    cout << "  Enter Starting Balance (PKR): ";
    if (!(cin >> balance)) { clearBadInput(); cout << RED << "\n  Error: Invalid balance.\n" << RESET; return; }

    cout << "  Is this wallet an approved Event Organizer? (1 = Yes, 0 = No): ";
    if (!(cin >> orgChoice)) { clearBadInput(); cout << RED << "\n  Error: Invalid choice.\n" << RESET; return; }
    cin.ignore(10000, '\n');

    Wallet created;
    string errMsg;
    if (createWalletCore(walletID, ownerName, balance, (orgChoice == 1), created, errMsg))
    {
        cout << GREEN << "\n  Success! Wallet '" << created.walletID << "' created for "
             << created.ownerName << " (" << (created.isPoAOrganizer ? "Event Organizer" : "Student") << ").\n" << RESET;
    }
    else
        cout << RED << "\n  Error: " << errMsg << "\n" << RESET;
}

// Option 3: Prompts for PoA event details and calls createEventCore()
void createEvent()
{
    string organizerID, eventName;
    double basePrice = 0.0;
    int totalSupply = 0;

    cout << "\n  Enter Organizer Wallet ID: ";
    cin >> organizerID;
    cout << "  Enter Event Name: ";
    eventName = readSafeText();

    cout << "  Enter Official Ticket Price (PKR): ";
    if (!(cin >> basePrice)) { clearBadInput(); cout << RED << "\n  Error: Invalid price.\n" << RESET; return; }

    cout << "  Enter Total Number of Seats: ";
    if (!(cin >> totalSupply)) { clearBadInput(); cout << RED << "\n  Error: Invalid seat count.\n" << RESET; return; }
    cin.ignore(10000, '\n');

    Event created;
    string errMsg;
    if (createEventCore(organizerID, eventName, basePrice, totalSupply, created, errMsg))
    {
        cout << GREEN << "\n  Success! Event #" << created.eventID << " ('" << created.eventName
             << "') is now live at " << created.basePrice << " PKR per ticket.\n" << RESET;
    }
    else
        cout << RED << "\n  " << errMsg << "\n" << RESET;
}

// Option 7: Prompts for a Ticket ID and renders its ASCII QR Pass
void generateTicketQR()
{
    int ticketID = 0;
    cout << "\n  Enter Ticket ID to view QR Pass: ";
    if (!(cin >> ticketID)) { clearBadInput(); cout << RED << "\n  Error: Invalid Ticket ID.\n" << RESET; return; }
    cin.ignore(10000, '\n');
    renderTicketQR(ticketID);
}

// Option 4: Prompts for MINT, RESALE, or CHECKIN details and submits to Mempool
void createTransaction()
{
    int choice = 0;
    cout << ORANGE << "\n  What would you like to do?\n" << RESET
         << "    1. Issue New Ticket (Organizer to Student)\n"
         << "    2. Resell Ticket (Student to Student - Max 1.2x price)\n"
         << "    3. Scan Ticket at Venue Gate (One-Time Entry)\n\n"
         << "  Enter choice: ";
    if (!(cin >> choice)) { clearBadInput(); cout << RED << "\n  Invalid option selected.\n" << RESET; return; }

    string type, sender, receiver;
    int eventID = 0, ticketID = 0;
    double amount = 0.0, fee = 0.0;

    if (choice == 1)
    {
        type = "MINT";
        cout << "  Enter Organizer Wallet ID: "; cin >> sender;
        cout << "  Enter Student Buyer Wallet ID: "; cin >> receiver;
        cout << "  Enter Event ID: "; cin >> eventID;
    }
    else if (choice == 2)
    {
        type = "RESALE";
        cout << "  Enter Current Owner Wallet ID: "; cin >> sender;
        cout << "  Enter New Buyer Wallet ID: "; cin >> receiver;
        cout << "  Enter Ticket ID to resell: "; cin >> ticketID;
        cout << "  Enter Resale Price (PKR): "; cin >> amount;
    }
    else if (choice == 3)
    {
        type = "CHECKIN";
        receiver = "VENUE_GATE";
        cout << "  Enter Ticket Owner Wallet ID: "; cin >> sender;
        cout << "  Enter Ticket ID being scanned: "; cin >> ticketID;
    }
    else
    {
        cin.ignore(10000, '\n');
        cout << RED << "\n  Invalid option selected.\n" << RESET;
        return;
    }

    cout << "  Enter Miner Fee (PKR): ";
    if (!(cin >> fee)) { clearBadInput(); cout << RED << "\n  Rejected: Invalid numeric value.\n" << RESET; return; }
    cin.ignore(10000, '\n');

    Transaction created;
    string errMsg;
    if (createTransactionCore(type, sender, receiver, eventID, ticketID, amount, fee, created, errMsg))
        cout << GREEN << "\n  Approved! Transaction " << created.transactionID << " added to Mempool.\n" << RESET;
    else
        cout << RED << "\n  Rejected: " << errMsg << "\n" << RESET;
}

// Option 6: Prompts for Miner Wallet ID and triggers Proof-of-Work mining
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
        cout << RED << "\n  Error: " << res.error << "\n" << RESET;
}
