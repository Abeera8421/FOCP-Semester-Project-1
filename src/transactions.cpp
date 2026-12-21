#include "transactions.h"
#include "crypto.h"
#include "state.h"
#include "tickets.h"

#include <ctime>
#include <iostream>
#include <utility>

using namespace std;

// ---------------- CREATE & SIGN TRANSACTION ----------------

// Builds a MINT, RESALE, or CHECKIN transaction, signs it with the sender's
// private key, validates all smart rules, and queues it in the Mempool.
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
        errMsg = "Mempool is full! Mine a block first.";
        return false;
    }

    Transaction newTx = { "", type, sender, receiver, eventID, ticketID, amount, fee, time(nullptr), "", "PENDING" };

    if (type == "MINT")
    {
        // Primary issuance always uses the event's official base price
        int eventIndex = findEvent(eventID);
        if (eventIndex != -1)
            newTx.amount = events[eventIndex].basePrice;

        // Auto-assign the next available Ticket ID starting from 1001
        if (newTx.ticketID <= 0)
        {
            int nextID = 1001 + ticketCount + mempoolCount;
            while (findTicket(nextID) != -1)
                nextID++;
            newTx.ticketID = nextID;
        }
    }
    else if (type == "CHECKIN")
    {
        // Venue gate check-ins transfer no PKR (only the miner verification fee)
        newTx.receiver = "VENUE_GATE";
        newTx.amount   = 0.0;
    }
    else if (type != "RESALE")
    {
        errMsg = "Invalid type. Must be MINT, RESALE, or CHECKIN.";
        return false;
    }

    newTx.transactionID = "TX-" + to_string(totalTxConfirmed + totalTxRejected + mempoolCount + 1);

    // Cryptographically sign the transaction using the sender's private key
    int senderIndex = findWallet(sender);
    if (senderIndex != -1)
        newTx.signature = signTransaction(newTx, wallets[senderIndex].privateKey);

    // Only add to the waiting list (Mempool) if all smart rules pass
    if (validateTransactionCore(newTx, errMsg))
    {
        mempool[mempoolCount++] = newTx;
        outTx = newTx;
        return true;
    }

    totalTxRejected++;
    return false;
}

// ---------------- SMART RULES ENGINE ----------------

// Enforces digital signature authenticity, PoA ticket issuance, the 1.2x
// anti-scalping resale price cap, and one-time venue gate check-in.
bool validateTransactionCore(Transaction& tx, string& errMsg)
{
    int senderIndex = findWallet(tx.sender);
    if (senderIndex == -1 || tx.amount < 0 || tx.fee < 0 || !verifySignature(tx))
    {
        errMsg = "Invalid sender wallet, negative amount, or bad digital signature.";
        return false;
    }

    // Rule 1 (MINT): Only PoA Organizers can issue tickets within seat capacity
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
            errMsg = "Buyer wallet not found or event is sold out.";
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            errMsg = "Buyer has insufficient PKR balance.";
            return false;
        }
        return true;
    }

    // Rule 2 (RESALE): Prevents ticket scalping by capping price at 1.2x face value
    if (tx.type == "RESALE")
    {
        int buyerIndex  = findWallet(tx.receiver);
        int ticketIndex = findTicket(tx.ticketID);

        if (buyerIndex == -1 || ticketIndex == -1 || tx.sender == tx.receiver)
        {
            errMsg = "Invalid buyer, ticket not found, or self-transfer.";
            return false;
        }
        if (tickets[ticketIndex].ownerID != tx.sender || tickets[ticketIndex].state != "VALID")
        {
            errMsg = "You do not own this ticket, or it is already USED.";
            return false;
        }

        double maxAllowed = tickets[ticketIndex].originalPrice * 1.20;
        if (tx.amount > maxAllowed)
        {
            errMsg = "Anti-Scalping Rule: Price exceeds 1.2x face value (" + to_string(maxAllowed) + " PKR).";
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            errMsg = "Buyer has insufficient PKR balance.";
            return false;
        }
        return true;
    }

    // Rule 3 (CHECKIN): Prevents duplicate gate entry once a ticket is marked USED
    if (tx.type == "CHECKIN")
    {
        int ticketIndex = findTicket(tx.ticketID);
        if (ticketIndex == -1 || tickets[ticketIndex].ownerID != tx.sender)
        {
            errMsg = "Ticket not found or belongs to another wallet.";
            return false;
        }
        if (tickets[ticketIndex].state == "USED")
        {
            errMsg = "Double-Entry Blocked: Ticket has ALREADY been scanned at the gate!";
            return false;
        }
        if (wallets[senderIndex].balance < tx.fee)
        {
            errMsg = "Insufficient balance for gate verification fee.";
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

// ---------------- MEMPOOL DISPLAY & PROOF-OF-WORK MINING ----------------

// Lists all unconfirmed (PENDING) transactions waiting to be mined into a block.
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

// Mines a new block: sorts Mempool by highest fee, executes ticket/balance updates,
// solves the Proof-of-Work nonce puzzle, and links the Block* onto the chain.
MineResult mineBlockCore(const string& minerID)
{
    MineResult result{false, "", nullptr, 0, 0.0, 0, 0.0};

    int minerIndex = findWallet(minerID);
    if (minerIndex == -1)
    {
        result.error = "Miner wallet not found.";
        return result;
    }

    // Step 1: Priority Fee Sort (Bubble sort so highest-fee transactions confirm first)
    for (int i = 0; i < mempoolCount - 1; i++)
    {
        for (int j = 0; j < mempoolCount - i - 1; j++)
        {
            if (mempool[j].fee < mempool[j + 1].fee)
                swap(mempool[j], mempool[j + 1]);
        }
    }

    // Step 2: Dynamically allocate a new Block node on the heap
    Block* newBlock = new Block();
    newBlock->blockNumber      = chain.blockCount;
    newBlock->timestamp        = time(nullptr);
    newBlock->previousHash     = (chain.latest != nullptr) ? chain.latest->currentHash : "0000000000000000";
    newBlock->nonce            = 0;
    newBlock->difficulty       = (chain.difficulty > 0) ? chain.difficulty : 3;
    newBlock->transactionCount = 0;
    newBlock->next             = nullptr;

    // Step 3: Insert Coinbase reward transaction paying the miner 50 PKR
    double reward = (chain.miningReward > 0) ? chain.miningReward : 50.0;
    newBlock->transactions[newBlock->transactionCount++] = {
        "TX-REWARD-" + to_string(newBlock->blockNumber), "COINBASE", "NETWORK", minerID,
        0, 0, reward, 0.0, newBlock->timestamp, "MINING_REWARD", "CONFIRMED"
    };
    wallets[minerIndex].balance += reward;

    // Step 4: Pack up to MAX_TX_PER_BLOCK transactions and apply state changes
    int packedCount = 0, processed = 0;
    double collectedFees = 0.0;

    for (int i = 0; i < mempoolCount && newBlock->transactionCount < MAX_TX_PER_BLOCK; i++)
    {
        processed++;
        Transaction tx = mempool[i];

        // Re-check validity against live balances/supply to prevent intra-block double-spending
        string recheckErr;
        if (!validateTransactionCore(tx, recheckErr))
        {
            totalTxRejected++;
            continue;
        }

        int senderIdx = findWallet(tx.sender);
        int buyerIdx  = findWallet(tx.receiver);

        if (tx.type == "MINT")
        {
            if (ticketCount >= MAX_TICKETS) { totalTxRejected++; continue; }
            int eventIdx = findEvent(tx.eventID);
            wallets[buyerIdx].balance  -= (tx.amount + tx.fee);
            wallets[senderIdx].balance += tx.amount;

            // Bind initial QR security seal to ticketID + buyer wallet
            string seal = calculateHash(to_string(tx.ticketID) + tx.receiver);
            tickets[ticketCount++] = { tx.ticketID, tx.eventID, tx.receiver, events[eventIdx].basePrice, "VALID", seal };
            events[eventIdx].mintedCount++;
        }
        else if (tx.type == "RESALE")
        {
            int ticketIdx = findTicket(tx.ticketID);
            wallets[buyerIdx].balance  -= (tx.amount + tx.fee);
            wallets[senderIdx].balance += tx.amount;

            // Transfer ticket ownership & regenerate QR seal to invalidate old screenshots
            tickets[ticketIdx].ownerID    = tx.receiver;
            tickets[ticketIdx].qrPassSeal = calculateHash(to_string(tx.ticketID) + tx.receiver);
        }
        else if (tx.type == "CHECKIN")
        {
            int ticketIdx = findTicket(tx.ticketID);
            wallets[senderIdx].balance -= tx.fee;
            tickets[ticketIdx].state    = "USED"; // Permanently mark pass as scanned
        }

        collectedFees += tx.fee;
        tx.status = "CONFIRMED";
        newBlock->transactions[newBlock->transactionCount++] = tx;
        totalTxConfirmed++;
        packedCount++;
    }

    wallets[minerIndex].balance += collectedFees;
    totalFeesCollected          += collectedFees;

    // Remove processed transactions from the front of the Mempool array
    for (int i = processed; i < mempoolCount; i++)
        mempool[i - processed] = mempool[i];
    mempoolCount -= processed;

    // Step 5: Compute Merkle Root and iterate nonce until hash starts with leading zeros ("000")
    newBlock->merkleRoot = calculateMerkleRoot(newBlock->transactions, newBlock->transactionCount);
    string targetZeros(newBlock->difficulty, '0');
    clock_t startTime = clock();
    uint64_t attempts = 0;

    while (true)
    {
        attempts++;
        string header = to_string(newBlock->blockNumber) + "|" + to_string(newBlock->timestamp) + "|" +
                        newBlock->previousHash + "|" + newBlock->merkleRoot + "|" + to_string(newBlock->nonce);
        newBlock->currentHash = calculateHash(header);

        if (newBlock->currentHash.substr(0, newBlock->difficulty) == targetZeros)
            break;
        newBlock->nonce++;
    }

    // Step 6: Append the mined block node to the end of the singly-linked list
    if (chain.genesis == nullptr)
        chain.genesis = chain.latest = newBlock;
    else
    {
        chain.latest->next = newBlock;
        chain.latest       = newBlock;
    }

    double elapsed = static_cast<double>(clock() - startTime) / CLOCKS_PER_SEC;
    chain.blockCount++;
    totalBlocksMined++;
    totalHashAttempts += attempts;
    totalMiningTime   += elapsed;

    result = { true, "", newBlock, packedCount, collectedFees, attempts, elapsed };
    return result;
}
