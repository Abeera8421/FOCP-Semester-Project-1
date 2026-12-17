#include "ui.h"
#include "types.h"
#include <iostream>

using namespace std;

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

