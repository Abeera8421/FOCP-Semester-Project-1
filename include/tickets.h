#ifndef TICKETS_H
#define TICKETS_H

#include "types.h"
#include <string>

// Lookup helpers
int findWallet(std::string walletID);
int findEvent(int eventID);
int findTicket(int ticketID);

// Pure core operations (no console input)
bool createWalletCore(const std::string& walletID,
                      const std::string& ownerName,
                      double balance,
                      bool isOrganizer,
                      Wallet& outWallet,
                      std::string& errMsg);

bool createEventCore(const std::string& organizerID,
                     const std::string& eventName,
                     double basePrice,
                     int totalSupply,
                     Event& outEvent,
                     std::string& errMsg);

void renderTicketQR(int ticketID);
void displayWalletsAndTickets();

#endif // TICKETS_H
