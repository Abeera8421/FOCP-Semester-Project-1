#ifndef TICKETS_H
#define TICKETS_H

#include <string>

// Wallets, Events & Tickets Management
int findWallet(std::string walletID);
int findEvent(int eventID);
int findTicket(int ticketID);

void createWallet();
void createEvent();
void generateTicketQR();
void displayWalletsAndTickets();

#endif // TICKETS_H
