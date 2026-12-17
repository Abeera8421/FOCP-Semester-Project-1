#include "persistence.h"
#include "blockchain.h"
#include "state.h"
#include "types.h"

#include <cstdlib>
#include <fstream>
#include <iostream>

using namespace std;

string getDataFilePath()
{
    const char* envPath = getenv("TICKETCHAIN_DATA_FILE");
    if (envPath != nullptr && envPath[0] != '\0')
        return string(envPath);
    return "ticketchain_data.txt";
}

// Save Full State & Blockchain to File
bool saveData()
{
    const string filename = getDataFilePath();
    ofstream out(filename.c_str());
    if (!out.is_open())
    {
        return false;
    }

    // Session Stats
    out << totalBlocksMined << " " << totalTxConfirmed << " " << totalTxRejected << " "
        << totalHashAttempts << " " << totalMiningTime << " " << totalFeesCollected << "\n";

    // Wallets
    out << walletCount << "\n";
    for (int i = 0; i < walletCount; i++)
    {
        out << wallets[i].walletID << " " << wallets[i].ownerName << " "
            << wallets[i].privateKey << " " << wallets[i].publicKey << " "
            << wallets[i].balance << " " << wallets[i].isPoAOrganizer << "\n";
    }

    // Events
    out << eventCount << "\n";
    for (int i = 0; i < eventCount; i++)
    {
        out << events[i].eventID << " " << events[i].eventName << " "
            << events[i].basePrice << " " << events[i].totalSupply << " "
            << events[i].mintedCount << " " << events[i].organizerID << "\n";
    }

    // Tickets
    out << ticketCount << "\n";
    for (int i = 0; i < ticketCount; i++)
    {
        out << tickets[i].ticketID << " " << tickets[i].eventID << " "
            << tickets[i].ownerID << " " << tickets[i].originalPrice << " "
            << tickets[i].state << " " << tickets[i].qrPassSeal << "\n";
    }

    // Mempool
    out << mempoolCount << "\n";
    for (int i = 0; i < mempoolCount; i++)
    {
        out << mempool[i].transactionID << " " << mempool[i].type << " "
            << mempool[i].sender << " " << mempool[i].receiver << " "
            << mempool[i].eventID << " " << mempool[i].ticketID << " "
            << mempool[i].amount << " " << mempool[i].fee << " "
            << mempool[i].timestamp << " " << mempool[i].signature << " "
            << mempool[i].status << "\n";
    }

    // Blockchain
    out << chain.blockCount << " " << chain.difficulty << " " << chain.miningReward << "\n";
    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        out << curr->blockNumber << " " << curr->timestamp << " "
            << curr->previousHash << " " << curr->currentHash << " "
            << curr->merkleRoot << " " << curr->nonce << " "
            << curr->difficulty << " " << curr->transactionCount << "\n";
        for (int i = 0; i < curr->transactionCount; i++)
        {
            const Transaction& tx = curr->transactions[i];
            out << tx.transactionID << " " << tx.type << " "
                << tx.sender << " " << tx.receiver << " "
                << tx.eventID << " " << tx.ticketID << " "
                << tx.amount << " " << tx.fee << " "
                << tx.timestamp << " " << tx.signature << " "
                << tx.status << "\n";
        }
        curr = curr->next;
    }

    out.close();
    return true;
}

void saveBlockchain()
{
    const string filename = getDataFilePath();
    if (saveData())
        cout << GREEN << "\n  Blockchain & state saved successfully to '" << filename << "'.\n" << RESET;
    else
        cout << RED << "\n  Error: Could not open '" << filename << "' for saving.\n" << RESET;
}

// Load Full State & Blockchain from File
bool loadData()
{
    const string filename = getDataFilePath();
    ifstream in(filename.c_str());
    if (!in.is_open())
        return false;

    int savedBlocksMined = 0, savedTxConfirmed = 0, savedTxRejected = 0;
    uint64_t savedHashAttempts = 0;
    double savedMiningTime = 0.0, savedFeesCollected = 0.0;

    if (!(in >> savedBlocksMined >> savedTxConfirmed >> savedTxRejected
             >> savedHashAttempts >> savedMiningTime >> savedFeesCollected))
    {
        in.close();
        return false;
    }

    totalBlocksMined   = savedBlocksMined;
    totalTxConfirmed   = savedTxConfirmed;
    totalTxRejected    = savedTxRejected;
    totalHashAttempts  = savedHashAttempts;
    totalMiningTime    = savedMiningTime;
    totalFeesCollected = savedFeesCollected;

    in >> walletCount;
    for (int i = 0; i < walletCount; i++)
    {
        in >> wallets[i].walletID >> wallets[i].ownerName
           >> wallets[i].privateKey >> wallets[i].publicKey
           >> wallets[i].balance >> wallets[i].isPoAOrganizer;
    }

    in >> eventCount;
    for (int i = 0; i < eventCount; i++)
    {
        in >> events[i].eventID >> events[i].eventName
           >> events[i].basePrice >> events[i].totalSupply
           >> events[i].mintedCount >> events[i].organizerID;
    }

    in >> ticketCount;
    for (int i = 0; i < ticketCount; i++)
    {
        in >> tickets[i].ticketID >> tickets[i].eventID
           >> tickets[i].ownerID >> tickets[i].originalPrice
           >> tickets[i].state >> tickets[i].qrPassSeal;
    }

    in >> mempoolCount;
    for (int i = 0; i < mempoolCount; i++)
    {
        in >> mempool[i].transactionID >> mempool[i].type
           >> mempool[i].sender >> mempool[i].receiver
           >> mempool[i].eventID >> mempool[i].ticketID
           >> mempool[i].amount >> mempool[i].fee
           >> mempool[i].timestamp >> mempool[i].signature
           >> mempool[i].status;
    }

    int savedBlockCount = 0, savedDifficulty = 3;
    double savedReward = 50.0;
    if (in >> savedBlockCount >> savedDifficulty >> savedReward && savedBlockCount > 0)
    {
        freeBlockchain();
        chain.difficulty   = savedDifficulty;
        chain.miningReward = savedReward;

        for (int b = 0; b < savedBlockCount; b++)
        {
            Block* node = new Block();
            node->next = nullptr;
            in >> node->blockNumber >> node->timestamp
               >> node->previousHash >> node->currentHash
               >> node->merkleRoot >> node->nonce
               >> node->difficulty >> node->transactionCount;

            for (int t = 0; t < node->transactionCount; t++)
            {
                Transaction& tx = node->transactions[t];
                in >> tx.transactionID >> tx.type
                   >> tx.sender >> tx.receiver
                   >> tx.eventID >> tx.ticketID
                   >> tx.amount >> tx.fee
                   >> tx.timestamp >> tx.signature
                   >> tx.status;
            }

            if (chain.genesis == nullptr)
            {
                chain.genesis = node;
                chain.latest  = node;
            }
            else
            {
                chain.latest->next = node;
                chain.latest       = node;
            }
            chain.blockCount++;
        }
    }

    in.close();
    return true;
}

void loadBlockchain()
{
    const string filename = getDataFilePath();
    if (loadData())
    {
        cout << GREEN << "\n  Loaded saved blockchain (" << chain.blockCount << " blocks) from '" << filename << "'.\n" << RESET;
    }
}
