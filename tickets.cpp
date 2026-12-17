#include "tickets.h"
#include "types.h"
#include "ui.h"

#include <iostream>

using namespace std;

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

// 2. Create a Student or Event Organizer Wallet
void createWallet()
{
    if (walletCount >= MAX_WALLETS)
    {
        cout << RED << "\n  Cannot create wallet: Maximum wallet capacity reached.\n" << RESET;
        return;
    }

    Wallet newWallet;
    int organizerChoice;

    cout << "\n  Enter new Wallet ID (e.g., W1): ";
    cin >> newWallet.walletID;
    if (findWallet(newWallet.walletID) != -1)
    {
        cout << RED << "\n  Error: That Wallet ID already exists.\n" << RESET;
        return;
    }

    cout << "  Enter Owner Name: ";
    newWallet.ownerName = readSafeText();

    cout << "  Enter Starting Balance (PKR): ";
    cin >> newWallet.balance;
    if (newWallet.balance < 0)
    {
        cout << RED << "\n  Error: Starting balance cannot be negative.\n" << RESET;
        return;
    }

    cout << "  Is this wallet an approved Event Organizer? (1 = Yes, 0 = No): ";
    cin >> organizerChoice;
    newWallet.isPoAOrganizer = (organizerChoice == 1);

    // Create private and public keys seeded with our team roll numbers
    uint64_t teamSeed = (CMS_ID_1 ^ CMS_ID_2 ^ CMS_ID_3);
    newWallet.privateKey = 100000ULL + (walletCount + 1) * 7919ULL;
    newWallet.publicKey  = (newWallet.privateKey * 2654435761ULL) ^ teamSeed;

    wallets[walletCount] = newWallet;
    walletCount++;

    cout << GREEN << "\n  Success! Wallet '" << newWallet.walletID << "' created for "
         << newWallet.ownerName << " ("
         << (newWallet.isPoAOrganizer ? "Event Organizer" : "Student") << ").\n" << RESET;
}

// 3. Create an Official Event (Only Approved Organizers Allowed)
void createEvent()
{
    if (eventCount >= MAX_EVENTS)
    {
        cout << RED << "\n  Cannot create event: Maximum event limit reached.\n" << RESET;
        return;
    }

    string organizerID;
    cout << "\n  Enter Organizer Wallet ID: ";
    cin >> organizerID;

    int organizerIndex = findWallet(organizerID);
    if (organizerIndex == -1 || !wallets[organizerIndex].isPoAOrganizer)
    {
        cout << RED << "\n  Access Denied: Only approved Event Organizers can create events.\n" << RESET;
        return;
    }

    Event newEvent;
    newEvent.eventID     = eventCount + 1;
    newEvent.organizerID = organizerID;
    newEvent.mintedCount = 0;

    cout << "  Enter Event Name: ";
    newEvent.eventName = readSafeText();

    cout << "  Enter Official Ticket Price (PKR): ";
    cin >> newEvent.basePrice;

    cout << "  Enter Total Number of Seats: ";
    cin >> newEvent.totalSupply;

    if (newEvent.basePrice <= 0 || newEvent.totalSupply <= 0)
    {
        cout << RED << "\n  Error: Ticket price and seat count must be greater than zero.\n" << RESET;
        return;
    }

    events[eventCount] = newEvent;
    eventCount++;

    cout << GREEN << "\n  Success! Event #" << newEvent.eventID << " ('" << newEvent.eventName
         << "') is now live at " << newEvent.basePrice << " PKR per ticket.\n" << RESET;
}

// 4. Display a Ticket's ASCII QR Code Pass
void generateTicketQR()
{
    int ticketID;
    cout << "\n  Enter Ticket ID to view QR Pass: ";
    cin >> ticketID;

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
