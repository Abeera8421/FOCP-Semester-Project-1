#ifndef STATE_H
#define STATE_H

#include "types.h"

// ---------------- GLOBAL STATE DECLARATIONS ----------------
extern Wallet wallets[MAX_WALLETS];
extern Transaction mempool[MAX_TRANSACTIONS];
extern Event events[MAX_EVENTS];
extern Ticket tickets[MAX_TICKETS];
extern Blockchain chain;

extern int walletCount;
extern int mempoolCount;
extern int eventCount;
extern int ticketCount;

// Session Statistics
extern int totalBlocksMined;
extern int totalTxConfirmed;
extern int totalTxRejected;
extern uint64_t totalHashAttempts;
extern double totalMiningTime;
extern double totalFeesCollected;

#endif // STATE_H
