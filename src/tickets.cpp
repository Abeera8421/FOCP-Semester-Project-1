#include "tickets.h"
#include "state.h"
#include "types.h"

#include <iostream>

using namespace std;

// Helper to sanitize spaces for file persistence safety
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

// 1. Search Helpers (Return array index if found, or -1 if not found)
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

// 2. Create a Student or Event Organizer Wallet (Pure Core Logic)
bool createWalletCore(const string& walletID,
                      const string& ownerName,
                      double balance,
                      bool isOrganizer,
                      Wallet& outWallet,
                      string& errMsg)
{
    if (walletCount >= MAX_WALLETS)
    {
        errMsg = "Cannot create wallet: Maximum wallet capacity reached.";
        return false;
    }

    string safeWalletID  = sanitizeToken(walletID);
    string safeOwnerName = sanitizeToken(ownerName);

    if (safeWalletID.empty() || safeOwnerName.empty())
    {
        errMsg = "Wallet ID and owner name are required.";
        return false;
    }
    if (findWallet(safeWalletID) != -1)
    {
        errMsg = "That Wallet ID already exists.";
        return false;
    }
    if (balance < 0)
    {
        errMsg = "Starting balance cannot be negative.";
        return false;
    }

    Wallet newWallet;
    newWallet.walletID       = safeWalletID;
    newWallet.ownerName      = safeOwnerName;
    newWallet.balance        = balance;
    newWallet.isPoAOrganizer = isOrganizer;

    // Create private and public keys seeded with our team roll numbers
    uint64_t teamSeed = (CMS_ID_1 ^ CMS_ID_2 ^ CMS_ID_3);
    newWallet.privateKey = 100000ULL + (walletCount + 1) * 7919ULL;
    newWallet.publicKey  = (newWallet.privateKey * 2654435761ULL) ^ teamSeed;

    wallets[walletCount] = newWallet;
    walletCount++;
    outWallet = newWallet;
    return true;
}

// 3. Create an Official Event (Pure Core Logic)
bool createEventCore(const string& organizerID,
                     const string& eventName,
                     double basePrice,
                     int totalSupply,
                     Event& outEvent,
                     string& errMsg)
{
    if (eventCount >= MAX_EVENTS)
    {
        errMsg = "Cannot create event: Maximum event limit reached.";
        return false;
    }

    string safeOrganizerID = sanitizeToken(organizerID);
    string safeEventName   = sanitizeToken(eventName);

    int organizerIndex = findWallet(safeOrganizerID);
    if (organizerIndex == -1 || !wallets[organizerIndex].isPoAOrganizer)
    {
        errMsg = "Access Denied: Only approved Event Organizers can create events.";
        return false;
    }
    if (safeEventName.empty())
    {
        errMsg = "Event name is required.";
        return false;
    }
    if (basePrice <= 0 || totalSupply <= 0)
    {
        errMsg = "Ticket price and seat count must be greater than zero.";
        return false;
    }

    Event newEvent;
    newEvent.eventID     = eventCount + 1;
    newEvent.organizerID = safeOrganizerID;
    newEvent.mintedCount = 0;
    newEvent.eventName   = safeEventName;
    newEvent.basePrice   = basePrice;
    newEvent.totalSupply = totalSupply;

    events[eventCount] = newEvent;
    eventCount++;
    outEvent = newEvent;
    return true;
}

// 4. Display a Ticket's ASCII QR Code Pass
void renderTicketQR(int ticketID)
{
    int ticketIndex = findTicket(ticketID);
    if (ticketIndex == -1)
    {
        cout << RED << "\n  Error: Ticket #" << ticketID << " does not exist.\n" << RESET;
        return;
    }

    Ticket currentTicket = tickets[ticketIndex];
    string stateColor = (currentTicket.state == "VALID") ? GREEN : RED;

    cout << "\n";
    cout << CYAN << BOLD << "  +================================================+\n";
    cout << "  |              DIGITAL EVENT PASS                |\n";
    cout << "  +================================================+\n" << RESET;
    cout << "\n";
    cout << "    Ticket ID     : " << BOLD << "#" << currentTicket.ticketID << RESET
         << " (Event #" << currentTicket.eventID << ")\n";
    cout << "    Owner         : " << currentTicket.ownerID << "\n";
    cout << "    Status        : " << stateColor << BOLD << currentTicket.state << RESET << "\n";
    cout << "    Security Seal : " << YELLOW << currentTicket.qrPassSeal << RESET << "\n\n";

    // Draw an 8x8 visual QR code centered with clean indentation
    cout << CYAN << "                  +----------------+\n" << RESET;
    for (int row = 0; row < 8; row++)
    {
        cout << CYAN << "                  |" << RESET;
        for (int col = 0; col < 8; col++)
        {
            char letter = currentTicket.qrPassSeal[(row + col) % currentTicket.qrPassSeal.length()];
            if (letter % 2 == 0)
                cout << BOLD << "##" << RESET;
            else
                cout << "  ";
        }
        cout << CYAN << "|\n" << RESET;
    }
    cout << CYAN << "                  +----------------+\n\n";
    cout << BOLD << "  +================================================+\n" << RESET;
}

// 5. Display All Registered Wallets, Events & Issued Tickets
void displayWalletsAndTickets()
{
    cout << CYAN << BOLD << "\n  --- REGISTERED WALLETS (" << walletCount << ") ---\n\n" << RESET;
    if (walletCount == 0)
    {
        cout << "    No wallets created yet.\n";
    }
    else
    {
        for (int i = 0; i < walletCount; i++)
        {
            cout << "    " << BOLD << wallets[i].walletID << RESET
                 << " | Owner: " << wallets[i].ownerName
                 << " | Role: " << (wallets[i].isPoAOrganizer ? CYAN + string("PoA Organizer") : string("Student")) << RESET
                 << " | Balance: " << GREEN << wallets[i].balance << " PKR" << RESET
                 << " | PubKey: " << wallets[i].publicKey << "\n";
        }
    }

    cout << CYAN << BOLD << "\n  --- LIVE EVENTS (" << eventCount << ") ---\n\n" << RESET;
    if (eventCount == 0)
    {
        cout << "    No events created yet.\n";
    }
    else
    {
        for (int i = 0; i < eventCount; i++)
        {
            cout << "    Event #" << events[i].eventID << " | " << BOLD << events[i].eventName << RESET
                 << " | Organizer: " << events[i].organizerID
                 << " | Price: " << events[i].basePrice << " PKR"
                 << " | Minted: " << events[i].mintedCount << "/" << events[i].totalSupply << "\n";
        }
    }

    cout << CYAN << BOLD << "\n  --- ISSUED TICKETS (" << ticketCount << ") ---\n\n" << RESET;
    if (ticketCount == 0)
    {
        cout << "    No tickets minted yet.\n";
    }
    else
    {
        for (int i = 0; i < ticketCount; i++)
        {
            string stateColor = (tickets[i].state == "VALID") ? GREEN : RED;
            cout << "    Ticket #" << tickets[i].ticketID
                 << " | Event #" << tickets[i].eventID
                 << " | Owner: " << tickets[i].ownerID
                 << " | Face Value: " << tickets[i].originalPrice << " PKR"
                 << " | State: " << stateColor << BOLD << tickets[i].state << RESET
                 << " | Seal: " << YELLOW << tickets[i].qrPassSeal << RESET << "\n";
        }
    }
}
