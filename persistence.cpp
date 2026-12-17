#include "persistence.h"
#include "blockchain.h"
#include "types.h"
#include <fstream>
#include <iostream>
#include <string>

using namespace std;

void saveBlockchain()
{
    const string filename = "ticketchain_ledger.txt";
    ofstream out(filename.c_str());
    if (!out.is_open())
    {
        cout << RED << "\n  Error: Unable to save '" << filename << "'.\n" << RESET;
        return;
    }

    out << "META " << chain.blockCount << " " << chain.difficulty << " " << chain.miningReward << " "
        << totalBlocksMined << " " << totalTxConfirmed << " " << totalTxRejected << " "
        << totalHashAttempts << " " << totalMiningTime << " " << totalFeesCollected << "\n";

    out << "WALLETS " << walletCount << "\n";
    for (int i = 0; i < walletCount; i++)
    {
        out << wallets[i].walletID << " " << wallets[i].ownerName << " "
            << wallets[i].privateKey << " " << wallets[i].publicKey << " "
            << wallets[i].balance << " " << (wallets[i].isPoAOrganizer ? 1 : 0) << "\n";
    }

    out << "EVENTS " << eventCount << "\n";
    for (int i = 0; i < eventCount; i++)
    {
        out << events[i].eventID << " " << events[i].eventName << " "
            << events[i].basePrice << " " << events[i].totalSupply << " "
            << events[i].mintedCount << " " << events[i].organizerID << "\n";
    }

    out << "TICKETS " << ticketCount << "\n";
    for (int i = 0; i < ticketCount; i++)
    {
        out << tickets[i].ticketID << " " << tickets[i].eventID << " "
            << tickets[i].ownerID << " " << tickets[i].originalPrice << " "
            << tickets[i].state << " " << tickets[i].qrPassSeal << "\n";
    }

    out << "MEMPOOL " << mempoolCount << "\n";
    for (int i = 0; i < mempoolCount; i++)
    {
        const Transaction& t = mempool[i];
        out << t.transactionID << " " << t.type << " " << t.sender << " " << t.receiver << " "
            << t.eventID << " " << t.ticketID << " " << t.amount << " " << t.fee << " "
            << t.timestamp << " " << t.signature << " " << t.status << "\n";
    }

    int actualBlocks = 0;
    Block* counter = chain.genesis;
    while (counter != nullptr)
    {
        actualBlocks++;
        counter = counter->next;
    }

    out << "BLOCKS " << actualBlocks << "\n";
    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        out << "BLOCK " << curr->blockNumber << " " << curr->timestamp << " "
            << curr->previousHash << " " << curr->currentHash << " " << curr->merkleRoot << " "
            << curr->nonce << " " << curr->difficulty << " " << curr->transactionCount << "\n";

        for (int i = 0; i < curr->transactionCount; i++)
        {
            const Transaction& t = curr->transactions[i];
            out << "TX " << t.transactionID << " " << t.type << " " << t.sender << " " << t.receiver << " "
                << t.eventID << " " << t.ticketID << " " << t.amount << " " << t.fee << " "
                << t.timestamp << " " << t.signature << " " << t.status << "\n";
        }
        curr = curr->next;
    }

    out.close();
    cout << GREEN << "\n  Blockchain & state saved to '" << filename << "'.\n" << RESET;
}

void loadBlockchain()
{
    const string filename = "ticketchain_ledger.txt";
    ifstream in(filename.c_str());
    if (!in.is_open())
    {
        return;
    }

    string tag;
    int savedBlockCount = 0;
    int savedDiff = 3;
    double savedReward = 50.0;

    if (!(in >> tag) || tag != "META")
    {
        cout << RED << "\n  Warning: Ledger file header invalid; starting fresh.\n" << RESET;
        return;
    }

    if (!(in >> savedBlockCount >> savedDiff >> savedReward
            >> totalBlocksMined >> totalTxConfirmed >> totalTxRejected
            >> totalHashAttempts >> totalMiningTime >> totalFeesCollected))
    {
        cout << RED << "\n  Warning: Corrupted metadata in ledger file.\n" << RESET;
        return;
    }

    chain.difficulty = savedDiff;
    chain.miningReward = savedReward;

    if (!(in >> tag) || tag != "WALLETS" || !(in >> walletCount) || walletCount < 0 || walletCount > MAX_WALLETS)
    {
        walletCount = 0;
        return;
    }
    for (int i = 0; i < walletCount; i++)
    {
        int orgFlag = 0;
        in >> wallets[i].walletID >> wallets[i].ownerName
           >> wallets[i].privateKey >> wallets[i].publicKey
           >> wallets[i].balance >> orgFlag;
        wallets[i].isPoAOrganizer = (orgFlag != 0);
    }

    if (!(in >> tag) || tag != "EVENTS" || !(in >> eventCount) || eventCount < 0 || eventCount > MAX_EVENTS)
    {
        eventCount = 0;
        return;
    }
    for (int i = 0; i < eventCount; i++)
    {
        in >> events[i].eventID >> events[i].eventName
           >> events[i].basePrice >> events[i].totalSupply
           >> events[i].mintedCount >> events[i].organizerID;
    }

    if (!(in >> tag) || tag != "TICKETS" || !(in >> ticketCount) || ticketCount < 0 || ticketCount > MAX_TICKETS)
    {
        ticketCount = 0;
        return;
    }
    for (int i = 0; i < ticketCount; i++)
    {
        in >> tickets[i].ticketID >> tickets[i].eventID
           >> tickets[i].ownerID >> tickets[i].originalPrice
           >> tickets[i].state >> tickets[i].qrPassSeal;
    }

    if (!(in >> tag) || tag != "MEMPOOL" || !(in >> mempoolCount) || mempoolCount < 0 || mempoolCount > MAX_TRANSACTIONS)
    {
        mempoolCount = 0;
        return;
    }
    for (int i = 0; i < mempoolCount; i++)
    {
        Transaction& t = mempool[i];
        in >> t.transactionID >> t.type >> t.sender >> t.receiver
           >> t.eventID >> t.ticketID >> t.amount >> t.fee
           >> t.timestamp >> t.signature >> t.status;
    }

    int bCount = 0;
    if (!(in >> tag) || tag != "BLOCKS" || !(in >> bCount) || bCount < 0)
    {
        return;
    }

    freeBlockchain();
    for (int b = 0; b < bCount; b++)
    {
        string bTag;
        if (!(in >> bTag) || bTag != "BLOCK") break;

        Block* node = new Block();
        node->next = nullptr;
        node->transactionCount = 0;

        if (!(in >> node->blockNumber >> node->timestamp
                >> node->previousHash >> node->currentHash >> node->merkleRoot
                >> node->nonce >> node->difficulty >> node->transactionCount))
        {
            delete node;
            break;
        }

        if (node->transactionCount < 0 || node->transactionCount > MAX_TX_PER_BLOCK)
        {
            delete node;
            break;
        }

        for (int tIdx = 0; tIdx < node->transactionCount; tIdx++)
        {
            string txTag;
            Transaction& t = node->transactions[tIdx];
            if (!(in >> txTag) || txTag != "TX"
                || !(in >> t.transactionID >> t.type >> t.sender >> t.receiver
                        >> t.eventID >> t.ticketID >> t.amount >> t.fee
                        >> t.timestamp >> t.signature >> t.status))
            {
                node->transactionCount = tIdx;
                break;
            }
        }

        if (chain.genesis == nullptr)
        {
            chain.genesis = node;
            chain.latest = node;
        }
        else
        {
            chain.latest->next = node;
            chain.latest = node;
        }
        chain.blockCount++;
    }

    if (chain.blockCount == 0)
    {
        chain.blockCount = savedBlockCount;
    }

    in.close();
    cout << GREEN << "\n  Loaded saved ledger from '" << filename << "' (" << chain.blockCount << " blocks).\n" << RESET;
}
