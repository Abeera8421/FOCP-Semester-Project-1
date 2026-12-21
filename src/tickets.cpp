#include "tickets.h"
#include "state.h"
#include "types.h"

#include <iostream>

using namespace std;

// Converts spaces to underscores ('_') so multi-word names save cleanly
// into our space-delimited persistence file (ticketchain_data.txt).
static string sanitizeToken(const string& input)
{
    string cleaned = input;
    for (size_t i = 0; i < cleaned.length(); i++)
    {
        if (cleaned[i] == ' ')
            cleaned[i] = '_';
    }
    return cleaned;
}

// ---------------- LINEAR SEARCH HELPERS ----------------
// Scan global arrays by ID and return the index if found, or -1 if missing.

int findWallet(string walletID)
{
    for (int i = 0; i < walletCount; i++)
    {
        if (wallets[i].walletID == walletID)
            return i;
    }
    return -1;
}

int findEvent(int eventID)
{
    for (int i = 0; i < eventCount; i++)
    {
        if (events[i].eventID == eventID)
            return i;
    }
    return -1;
}

int findTicket(int ticketID)
{
    for (int i = 0; i < ticketCount; i++)
    {
        if (tickets[i].ticketID == ticketID)
            return i;
    }
    return -1;
}

// ---------------- WALLETS & POA EVENTS ----------------

// Registers a new Student or Proof-of-Authority (PoA) Organizer wallet
// and generates a deterministic private/public key pair seeded with team CMS IDs.
bool createWalletCore(const string& walletID,
                      const string& ownerName,
                      double balance,
                      bool isOrganizer,
                      Wallet& outWallet,
                      string& errMsg)
{
    if (walletCount >= MAX_WALLETS)
    {
        errMsg = "Maximum wallet capacity reached.";
        return false;
    }

    string safeID   = sanitizeToken(walletID);
    string safeName = sanitizeToken(ownerName);

    if (safeID.empty() || safeName.empty())
    {
        errMsg = "Wallet ID and owner name are required.";
        return false;
    }
    if (findWallet(safeID) != -1)
    {
        errMsg = "That Wallet ID already exists.";
        return false;
    }
    if (balance < 0)
    {
        errMsg = "Starting balance cannot be negative.";
        return false;
    }

    // Derive unique keys using the XOR combination of our 3 team CMS IDs
    uint64_t teamSeed = (CMS_ID_1 ^ CMS_ID_2 ^ CMS_ID_3);
    uint64_t privKey  = 100000ULL + (walletCount + 1) * 7919ULL;
    uint64_t pubKey   = (privKey * 2654435761ULL) ^ teamSeed;

    Wallet newWallet = { safeID, safeName, privKey, pubKey, balance, isOrganizer };
    wallets[walletCount++] = newWallet;
    outWallet = newWallet;
    return true;
}

// Creates a new campus event; enforces Proof-of-Authority (PoA) so only
// approved Event Organizers (isPoAOrganizer == true) can host events.
bool createEventCore(const string& organizerID,
                     const string& eventName,
                     double basePrice,
                     int totalSupply,
                     Event& outEvent,
                     string& errMsg)
{
    if (eventCount >= MAX_EVENTS)
    {
        errMsg = "Maximum event limit reached.";
        return false;
    }

    string safeOrg   = sanitizeToken(organizerID);
    string safeEvent = sanitizeToken(eventName);

    int orgIndex = findWallet(safeOrg);
    if (orgIndex == -1 || !wallets[orgIndex].isPoAOrganizer)
    {
        errMsg = "Access Denied: Only approved Event Organizers can create events.";
        return false;
    }
    if (safeEvent.empty() || basePrice <= 0 || totalSupply <= 0)
    {
        errMsg = "Valid event name, price (> 0), and seats (> 0) are required.";
        return false;
    }

    Event newEvent = { eventCount + 1, safeEvent, basePrice, totalSupply, 0, safeOrg };
    events[eventCount++] = newEvent;
    outEvent = newEvent;
    return true;
}

// ---------------- ASCII QR PASS & OVERVIEW TABLES ----------------

// Renders a Digital Event Pass with an 8x8 ASCII QR pattern generated directly
// from the ticket's 16-character 64-bit ARX security seal.
void renderTicketQR(int ticketID)
{
    int idx = findTicket(ticketID);
    if (idx == -1)
    {
        cout << RED << "\n  Error: Ticket #" << ticketID << " does not exist.\n" << RESET;
        return;
    }

    Ticket t = tickets[idx];
    string stateColor = (t.state == "VALID") ? GREEN : RED;

    cout << CYAN << BOLD << "\n  +================================================+\n"
         << "  |              DIGITAL EVENT PASS                |\n"
         << "  +================================================+\n\n" << RESET;
    cout << "    Ticket ID     : " << BOLD << "#" << t.ticketID << RESET << " (Event #" << t.eventID << ")\n"
         << "    Owner         : " << t.ownerID << "\n"
         << "    Status        : " << stateColor << BOLD << t.state << RESET << "\n"
         << "    Security Seal : " << YELLOW << t.qrPassSeal << RESET << "\n\n";

    // Map each character of the 16-char hash onto an 8x8 grid (even ASCII = '##', odd = '  ')
    cout << CYAN << "                  +----------------+\n" << RESET;
    for (int row = 0; row < 8; row++)
    {
        cout << CYAN << "                  |" << RESET;
        for (int col = 0; col < 8; col++)
        {
            char ch = t.qrPassSeal[(row + col) % t.qrPassSeal.length()];
            cout << (ch % 2 == 0 ? BOLD + string("##") + RESET : "  ");
        }
        cout << CYAN << "|\n" << RESET;
    }
    cout << CYAN << "                  +----------------+\n\n" << RESET;
    cout << BOLD << "  +================================================+\n" << RESET;
}

// Prints formatted tables of all registered wallets, live events, and issued tickets.
void displayWalletsAndTickets()
{
    cout << CYAN << BOLD << "\n  --- REGISTERED WALLETS (" << walletCount << ") ---\n\n" << RESET;
    if (walletCount == 0)
        cout << "    No wallets created yet.\n";
    for (int i = 0; i < walletCount; i++)
    {
        cout << "    " << BOLD << wallets[i].walletID << RESET << " | Owner: " << wallets[i].ownerName
             << " | Role: " << (wallets[i].isPoAOrganizer ? CYAN + string("PoA Organizer") : string("Student")) << RESET
             << " | Balance: " << GREEN << wallets[i].balance << " PKR" << RESET
             << " | PubKey: " << wallets[i].publicKey << "\n";
    }

    cout << CYAN << BOLD << "\n  --- LIVE EVENTS (" << eventCount << ") ---\n\n" << RESET;
    if (eventCount == 0)
        cout << "    No events created yet.\n";
    for (int i = 0; i < eventCount; i++)
    {
        cout << "    Event #" << events[i].eventID << " | " << BOLD << events[i].eventName << RESET
             << " | Organizer: " << events[i].organizerID
             << " | Price: " << events[i].basePrice << " PKR"
             << " | Minted: " << events[i].mintedCount << "/" << events[i].totalSupply << "\n";
    }

    cout << CYAN << BOLD << "\n  --- ISSUED TICKETS (" << ticketCount << ") ---\n\n" << RESET;
    if (ticketCount == 0)
        cout << "    No tickets minted yet.\n";
    for (int i = 0; i < ticketCount; i++)
    {
        string stateColor = (tickets[i].state == "VALID") ? GREEN : RED;
        cout << "    Ticket #" << tickets[i].ticketID << " | Event #" << tickets[i].eventID
             << " | Owner: " << tickets[i].ownerID << " | Face Value: " << tickets[i].originalPrice << " PKR"
             << " | State: " << stateColor << BOLD << tickets[i].state << RESET
             << " | Seal: " << YELLOW << tickets[i].qrPassSeal << RESET << "\n";
    }
}
