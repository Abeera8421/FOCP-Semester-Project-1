#include "transactions.h"
#include "crypto.h"
#include "state.h"
#include "tickets.h"

#include <ctime>
#include <iostream>
#include <utility>

using namespace std;

// 1. Create a Ticket Action (Pure Core Logic: MINT, RESALE, CHECKIN)
bool createTransactionCore(const string& type,
                           const string& sender,
                           const string& receiver,
                           int eventID,
                           int ticketID,
                           double amount,
                           double fee,
                           Transaction& outTx,
                           string& errMsg)
{
    if (mempoolCount >= MAX_TRANSACTIONS)
    {
        errMsg = "Waiting list (Mempool) is full! Mine a block first.";
        return false;
    }

    Transaction newTx;
    newTx.type     = type;
    newTx.sender   = sender;
    newTx.receiver = receiver;
    newTx.eventID  = eventID;
    newTx.ticketID = ticketID;
    newTx.amount   = amount;
    newTx.fee      = fee;

    if (type == "MINT")
    {
        int eventIndex = findEvent(newTx.eventID);
        if (eventIndex != -1)
            newTx.amount = events[eventIndex].basePrice;
        if (newTx.ticketID <= 0)
        {
            int nextTicketID = 1001 + ticketCount + mempoolCount;
            while (findTicket(nextTicketID) != -1)
                nextTicketID++;
            newTx.ticketID = nextTicketID;
        }
    }
    else if (type == "CHECKIN")
    {
        newTx.receiver = "VENUE_GATE";
        newTx.amount   = 0.0;
    }
    else if (type != "RESALE")
    {
        errMsg = "Invalid transaction type. Must be MINT, RESALE, or CHECKIN.";
        return false;
    }

    newTx.transactionID = "TX-" + to_string(totalTxConfirmed + totalTxRejected + mempoolCount + 1);
    newTx.timestamp     = time(nullptr);
    newTx.status        = "PENDING";

    // Sign the transaction using the sender's private key
    int senderIndex = findWallet(newTx.sender);
    if (senderIndex != -1)
    {
        newTx.signature = signTransaction(newTx, wallets[senderIndex].privateKey);
    }

    if (validateTransactionCore(newTx, errMsg))
    {
        mempool[mempoolCount] = newTx;
        mempoolCount++;
        outTx = newTx;
        return true;
    }

    totalTxRejected++;
    return false;
}

// 2. Check Smart Rules (Organizer Permission, 1.2x Price Cap, One-Time Gate Entry)
bool validateTransactionCore(Transaction& tx, string& errMsg)
{
    int senderIndex = findWallet(tx.sender);
    if (senderIndex == -1 || tx.amount < 0 || tx.fee < 0 || !verifySignature(tx))
    {
        errMsg = "Sender wallet not found, negative amount, or invalid signature.";
        return false;
    }

    // Rule 1: Issuing a brand-new ticket
    if (tx.type == "MINT")
    {
        int buyerIndex = findWallet(tx.receiver);
        int eventIndex = findEvent(tx.eventID);

        if (!wallets[senderIndex].isPoAOrganizer)
        {
            errMsg = "Only approved Event Organizers can issue new tickets.";
            return false;
        }
        if (buyerIndex == -1 || eventIndex == -1 || events[eventIndex].mintedCount >= events[eventIndex].totalSupply)
        {
            errMsg = "Buyer wallet does not exist or the event is sold out.";
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            errMsg = "Buyer does not have enough balance to pay for the ticket and fee.";
            return false;
        }
        return true;
    }

    // Rule 2: Reselling a ticket between students (Max 1.2x original price)
    if (tx.type == "RESALE")
    {
        int buyerIndex  = findWallet(tx.receiver);
        int ticketIndex = findTicket(tx.ticketID);

        if (buyerIndex == -1 || ticketIndex == -1 || tx.sender == tx.receiver)
        {
            errMsg = "Invalid buyer, invalid ticket, or cannot sell a ticket to yourself.";
            return false;
        }
        if (tickets[ticketIndex].ownerID != tx.sender || tickets[ticketIndex].state != "VALID")
        {
            errMsg = "You do not own this ticket, or it has already been used.";
            return false;
        }

        double maxAllowedPrice = tickets[ticketIndex].originalPrice * 1.20;
        if (tx.amount > maxAllowedPrice)
        {
            errMsg = "Anti-Scalping Rule: Resale price cannot exceed 1.2x face value (" +
                     to_string(maxAllowedPrice) + " PKR).";
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            errMsg = "Buyer does not have enough balance.";
            return false;
        }
        return true;
    }

    // Rule 3: Scanning a ticket at the venue gate (One-time entry)
    if (tx.type == "CHECKIN")
    {
        int ticketIndex = findTicket(tx.ticketID);
        if (ticketIndex == -1 || tickets[ticketIndex].ownerID != tx.sender)
        {
            errMsg = "Ticket does not exist or belongs to someone else.";
            return false;
        }
        if (tickets[ticketIndex].state == "USED")
        {
            errMsg = "Double-Entry Blocked: This ticket has ALREADY been scanned at the gate!";
            return false;
        }
        if (wallets[senderIndex].balance < tx.fee)
        {
            errMsg = "Insufficient balance to pay the gate verification fee.";
            return false;
        }
        return true;
    }

    errMsg = "Unsupported transaction type.";
    return false;
}

bool validateTransaction(Transaction& tx)
{
    string errMsg;
    if (!validateTransactionCore(tx, errMsg))
    {
        cout << RED << "\n  Rejected: " << errMsg << "\n" << RESET;
        return false;
    }
    return true;
}

// 3. Show All Pending Transactions in the Waiting List (Mempool)
void displayMempool()
{
    cout << YELLOW << BOLD << "\n  --- WAITING LIST / MEMPOOL (" << mempoolCount << " Pending) ---\n\n" << RESET;
    if (mempoolCount == 0)
    {
        cout << "    No pending transactions right now.\n";
        return;
    }

    for (int i = 0; i < mempoolCount; i++)
    {
        cout << "    " << YELLOW << mempool[i].transactionID << RESET
             << " | Action: " << BOLD << mempool[i].type << RESET
             << " | From: " << mempool[i].sender << " -> To: " << mempool[i].receiver
             << " | Ticket #" << mempool[i].ticketID
             << " | Fee: " << GREEN << mempool[i].fee << " PKR\n" << RESET;
    }
}

// 4. Mine a New Block (Pure Core Logic: Highest Fee First + Update Ownership & Balances)
MineResult mineBlockCore(const string& minerID)
{
    MineResult result{false, "", nullptr, 0, 0.0, 0, 0.0};

    int minerIndex = findWallet(minerID);
    if (minerIndex == -1)
    {
        result.error = "Miner wallet not found.";
        return result;
    }

    // Sort waiting list so transactions with the highest fee get mined first
    for (int i = 0; i < mempoolCount - 1; i++)
    {
        for (int j = 0; j < mempoolCount - i - 1; j++)
        {
            if (mempool[j].fee < mempool[j + 1].fee)
            {
                swap(mempool[j], mempool[j + 1]);
            }
        }
    }

    // Create a new Block in dynamic memory
    Block* newBlock = new Block();
    newBlock->blockNumber      = chain.blockCount;
    newBlock->timestamp        = time(nullptr);
    newBlock->previousHash     = (chain.latest != nullptr) ? chain.latest->currentHash : "0000000000000000";
    newBlock->nonce            = 0;
    newBlock->difficulty       = (chain.difficulty > 0) ? chain.difficulty : 3;
    newBlock->transactionCount = 0;
    newBlock->next             = nullptr;

    // Give the miner their block mining reward (Coinbase transaction)
    double rewardAmount = (chain.miningReward > 0) ? chain.miningReward : 50.0;
    Transaction rewardTx = {
        "TX-REWARD-" + to_string(newBlock->blockNumber), "COINBASE", "NETWORK", minerID,
        0, 0, rewardAmount, 0.0, newBlock->timestamp, "MINING_REWARD", "CONFIRMED"
    };
    newBlock->transactions[newBlock->transactionCount++] = rewardTx;
    wallets[minerIndex].balance += rewardAmount;

    // Process pending transactions and update balances/tickets
    int packedCount = 0;
    int processedFromMempool = 0;
    double collectedFees = 0.0;

    for (int i = 0; i < mempoolCount && newBlock->transactionCount < MAX_TX_PER_BLOCK; i++)
    {
        processedFromMempool++;
        Transaction currentTx = mempool[i];

        // Re-validate against updated state to prevent intra-block double-spending or overselling
        string recheckErr;
        if (!validateTransactionCore(currentTx, recheckErr))
        {
            totalTxRejected++;
            continue;
        }

        int senderIndex = findWallet(currentTx.sender);
        int buyerIndex  = findWallet(currentTx.receiver);

        if (currentTx.type == "MINT")
        {
            if (ticketCount >= MAX_TICKETS)
            {
                totalTxRejected++;
                continue;
            }
            int eventIndex = findEvent(currentTx.eventID);
            wallets[buyerIndex].balance  -= (currentTx.amount + currentTx.fee);
            wallets[senderIndex].balance += currentTx.amount;

            string newSeal = calculateHash(to_string(currentTx.ticketID) + currentTx.receiver);
            tickets[ticketCount++] = {
                currentTx.ticketID, currentTx.eventID, currentTx.receiver,
                events[eventIndex].basePrice, "VALID", newSeal
            };
            events[eventIndex].mintedCount++;
        }
        else if (currentTx.type == "RESALE")
        {
            int ticketIndex = findTicket(currentTx.ticketID);
            wallets[buyerIndex].balance  -= (currentTx.amount + currentTx.fee);
            wallets[senderIndex].balance += currentTx.amount;

            tickets[ticketIndex].ownerID    = currentTx.receiver;
            tickets[ticketIndex].qrPassSeal = calculateHash(to_string(currentTx.ticketID) + currentTx.receiver);
        }
        else if (currentTx.type == "CHECKIN")
        {
            int ticketIndex = findTicket(currentTx.ticketID);
            wallets[senderIndex].balance -= currentTx.fee;
            tickets[ticketIndex].state    = "USED";
        }

        collectedFees += currentTx.fee;
        currentTx.status = "CONFIRMED";
        newBlock->transactions[newBlock->transactionCount++] = currentTx;
        totalTxConfirmed++;
        packedCount++;
    }

    wallets[minerIndex].balance += collectedFees;
    totalFeesCollected += collectedFees;

    // Remove processed (mined + skipped invalid) transactions from the waiting list
    for (int i = processedFromMempool; i < mempoolCount; i++)
    {
        mempool[i - processedFromMempool] = mempool[i];
    }
    mempoolCount -= processedFromMempool;

    // Calculate Merkle Root and solve Proof-of-Work puzzle
    newBlock->merkleRoot = calculateMerkleRoot(newBlock->transactions, newBlock->transactionCount);
    string targetZeros(newBlock->difficulty, '0');
    clock_t startTime = clock();
    uint64_t attempts = 0;

    while (true)
    {
        attempts++;
        string blockHeader = to_string(newBlock->blockNumber) + "|" + to_string(newBlock->timestamp) + "|" +
                             newBlock->previousHash + "|" + newBlock->merkleRoot + "|" + to_string(newBlock->nonce);
        newBlock->currentHash = calculateHash(blockHeader);

        if (newBlock->currentHash == "TEMP_HASH" || newBlock->currentHash.substr(0, newBlock->difficulty) == targetZeros)
            break;

        newBlock->nonce++;
    }

    // Attach the new block to the end of the linked list
    if (chain.genesis == nullptr)
    {
        chain.genesis = newBlock;
        chain.latest  = newBlock;
    }
    else
    {
        chain.latest->next = newBlock;
        chain.latest       = newBlock;
    }

    double elapsedSec = (double)(clock() - startTime) / CLOCKS_PER_SEC;
    chain.blockCount++;
    totalBlocksMined++;
    totalHashAttempts += attempts;
    totalMiningTime   += elapsedSec;

    result.success        = true;
    result.block          = newBlock;
    result.packedCount    = packedCount;
    result.collectedFees  = collectedFees;
    result.attempts       = attempts;
    result.elapsedSeconds = elapsedSec;
    return result;
}
