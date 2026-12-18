#ifndef TRANSACTIONS_H
#define TRANSACTIONS_H

#include "types.h"
#include <cstdint>
#include <string>

struct MineResult
{
    bool success;
    std::string error;
    Block* block;
    int packedCount;
    double collectedFees;
    uint64_t attempts;
    double elapsedSeconds;
};

// Pure core operations (no console input)
bool validateTransactionCore(Transaction& tx, std::string& errMsg);
bool validateTransaction(Transaction& tx);

bool createTransactionCore(const std::string& type,
                           const std::string& sender,
                           const std::string& receiver,
                           int eventID,
                           int ticketID,
                           double amount,
                           double fee,
                           Transaction& outTx,
                           std::string& errMsg);

void displayMempool();
MineResult mineBlockCore(const std::string& minerID);

#endif // TRANSACTIONS_H
