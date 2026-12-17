#include "transactions.h"
#include "crypto.h"
#include "tickets.h"

#include <ctime>
#include <iostream>
#include <utility>

using namespace std;

// 1. Create a Ticket Action (Issue New Ticket, Resell Ticket, or Scan at Gate)
void createTransaction()
{
    if (mempoolCount >= MAX_TRANSACTIONS)
    {
        cout << YELLOW << "\n  Waiting list (Mempool) is full! Mine a block first.\n" << RESET;
        return;
    }

    int actionChoice;
    cout << CYAN << "\n  What would you like to do?\n" << RESET
         << "    1. Issue New Ticket (Organizer to Student)\n"
         << "    2. Resell Ticket (Student to Student - Max 1.2x price)\n"
         << "    3. Scan Ticket at Venue Gate (One-Time Entry)\n\n"
         << "  Enter choice: ";
    cin >> actionChoice;

    Transaction newTx;
    newTx.eventID  = 0;
    newTx.ticketID = 0;
    newTx.amount   = 0;

    if (actionChoice == 1)
    {
        newTx.type = "MINT";
        cout << "  Enter Organizer Wallet ID: ";
        cin >> newTx.sender;
        cout << "  Enter Student Buyer Wallet ID: ";
        cin >> newTx.receiver;
        cout << "  Enter Event ID: ";
        cin >> newTx.eventID;

        int eventIndex = findEvent(newTx.eventID);
        if (eventIndex != -1)
            newTx.amount = events[eventIndex].basePrice;

        newTx.ticketID = 1001 + ticketCount + mempoolCount;
    }
    else if (actionChoice == 2)
    {
        newTx.type = "RESALE";
        cout << "  Enter Current Owner Wallet ID: ";
        cin >> newTx.sender;
        cout << "  Enter New Buyer Wallet ID: ";
        cin >> newTx.receiver;
        cout << "  Enter Ticket ID to resell: ";
        cin >> newTx.ticketID;
        cout << "  Enter Resale Price (PKR): ";
        cin >> newTx.amount;
    }
    else if (actionChoice == 3)
    {
        newTx.type     = "CHECKIN";
        newTx.receiver = "VENUE_GATE";
        cout << "  Enter Ticket Owner Wallet ID: ";
        cin >> newTx.sender;
        cout << "  Enter Ticket ID being scanned: ";
        cin >> newTx.ticketID;
    }
    else
    {
        cout << RED << "\n  Invalid option selected.\n" << RESET;
        return;
    }

    cout << "  Enter Miner Fee (PKR): ";
    cin >> newTx.fee;

    newTx.transactionID = "TX-" + to_string(totalTxConfirmed + mempoolCount + 1);
    newTx.timestamp     = time(nullptr);
    newTx.status        = "PENDING";

    // Sign the transaction using the sender's private key
    int senderIndex = findWallet(newTx.sender);
    if (senderIndex != -1)
    {
        newTx.signature = signTransaction(newTx, wallets[senderIndex].privateKey);
    }

    // Check all smart rules before adding to the waiting list
    if (validateTransaction(newTx))
    {
        mempool[mempoolCount] = newTx;
        mempoolCount++;
        cout << GREEN << "\n  Approved! Transaction " << newTx.transactionID
             << " added to the waiting list (Mempool).\n" << RESET;
    }
    else
    {
        totalTxRejected++;
    }
}

// 2. Check Smart Rules (Organizer Permission, 1.2x Price Cap, One-Time Gate Entry)
bool validateTransaction(Transaction& tx)
{
    int senderIndex = findWallet(tx.sender);
    if (senderIndex == -1 || tx.amount < 0 || tx.fee < 0 || !verifySignature(tx))
    {
        cout << RED << "\n  Rejected: Sender wallet not found, negative amount, or invalid signature.\n" << RESET;
        return false;
    }

    // Rule 1: Issuing a brand-new ticket
    if (tx.type == "MINT")
    {
        int buyerIndex = findWallet(tx.receiver);
        int eventIndex = findEvent(tx.eventID);

        if (!wallets[senderIndex].isPoAOrganizer)
        {
            cout << RED << "\n  Rejected: Only approved Event Organizers can issue new tickets.\n" << RESET;
            return false;
        }
        if (buyerIndex == -1 || eventIndex == -1 || events[eventIndex].mintedCount >= events[eventIndex].totalSupply)
        {
            cout << RED << "\n  Rejected: Buyer wallet does not exist or the event is sold out.\n" << RESET;
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            cout << RED << "\n  Rejected: Buyer does not have enough balance to pay for the ticket and fee.\n" << RESET;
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
            cout << RED << "\n  Rejected: Invalid buyer, invalid ticket, or cannot sell a ticket to yourself.\n" << RESET;
            return false;
        }
        if (tickets[ticketIndex].ownerID != tx.sender || tickets[ticketIndex].state != "VALID")
        {
            cout << RED << "\n  Rejected: You do not own this ticket, or it has already been used.\n" << RESET;
            return false;
        }

        double maxAllowedPrice = tickets[ticketIndex].originalPrice * 1.20;
        if (tx.amount > maxAllowedPrice)
        {
            cout << RED << BOLD << "\n  Rejected (Anti-Scalping Rule): Resale price cannot exceed 1.2x face value ("
                 << maxAllowedPrice << " PKR).\n" << RESET;
            return false;
        }
        if (wallets[buyerIndex].balance < tx.amount + tx.fee)
        {
            cout << RED << "\n  Rejected: Buyer does not have enough balance.\n" << RESET;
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
            cout << RED << "\n  Rejected: Ticket does not exist or belongs to someone else.\n" << RESET;
            return false;
        }
        if (tickets[ticketIndex].state == "USED")
        {
            cout << RED << BOLD << "\n  Rejected (Double-Entry Blocked): This ticket has ALREADY been scanned at the gate!\n" << RESET;
            return false;
        }
        if (wallets[senderIndex].balance < tx.fee)
        {
            cout << RED << "\n  Rejected: Insufficient balance to pay the gate verification fee.\n" << RESET;
            return false;
        }
        return true;
    }

    return false;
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

// 4. Mine a New Block (Highest Fee First + Update Ownership & Balances)
void mineBlock()
{
    string minerID;
    cout << "\n  Enter Miner Wallet ID: ";
    cin >> minerID;

    int minerIndex = findWallet(minerID);
    if (minerIndex == -1)
    {
        cout << RED << "\n  Error: Miner wallet not found.\n" << RESET;
        return;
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
    double collectedFees = 0.0;

    for (int i = 0; i < mempoolCount && newBlock->transactionCount < MAX_TX_PER_BLOCK; i++)
    {
        Transaction currentTx = mempool[i];
        int senderIndex = findWallet(currentTx.sender);
        int buyerIndex  = findWallet(currentTx.receiver);

        if (currentTx.type == "MINT")
        {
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

    // Remove mined transactions from the waiting list
    for (int i = packedCount; i < mempoolCount; i++)
    {
        mempool[i - packedCount] = mempool[i];
    }
    mempoolCount -= packedCount;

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

    chain.blockCount++;
    totalBlocksMined++;
    totalHashAttempts += attempts;
    totalMiningTime   += (double)(clock() - startTime) / CLOCKS_PER_SEC;

    cout << GREEN << BOLD << "\n  Success! Block #" << newBlock->blockNumber << " has been mined!\n" << RESET
         << "  Block Hash: " << CYAN << newBlock->currentHash << RESET
         << " | Nonce: " << newBlock->nonce << "\n";
}
