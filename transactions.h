#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "types.h"

// Transactions, Smart Rules, Mempool & Mining
void createTransaction();
bool validateTransaction(Transaction& tx);
void displayMempool();
void mineBlock();

#endif // TRANSACTIONS_H
