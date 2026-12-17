#include "state.h"

// ---------------- GLOBAL STATE DEFINITIONS ----------------

Wallet wallets[MAX_WALLETS];
Transaction mempool[MAX_TRANSACTIONS];
Event events[MAX_EVENTS];
Ticket tickets[MAX_TICKETS];
Blockchain chain;

int walletCount = 0;
int mempoolCount = 0;
int eventCount = 0;
int ticketCount = 0;

// Session Statistics
int totalBlocksMined = 0;
int totalTxConfirmed = 0;
int totalTxRejected = 0;
uint64_t totalHashAttempts = 0;
double totalMiningTime = 0.0;
double totalFeesCollected = 0.0;
