#include "blockchain.h"
#include "types.h"
#include <iostream>

using namespace std;

void initGenesisBlock() { /* TODO */ }
void verifyBlockchain() { /* TODO */ }
void freeBlockchain() { /* TODO */ }

void displayBlockchain()
{
    cout << GREEN << BOLD << "\n  --- BLOCKCHAIN EXPLORER (Blocks: " << chain.blockCount << ") ---\n\n" << RESET;
    if (chain.genesis == nullptr)
    {
        cout << RED << "    Chain is empty (no genesis block found).\n" << RESET;
        return;
    }

    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        cout << CYAN << BOLD << "  [Block #" << curr->blockNumber << "]" << RESET
             << " Time: " << curr->timestamp
             << " | Diff: " << curr->difficulty
             << " | Nonce: " << YELLOW << curr->nonce << RESET << "\n";
        cout << "    Prev Hash  : " << curr->previousHash << "\n";
        cout << "    Merkle Root: " << curr->merkleRoot << "\n";
        cout << "    Block Hash : " << GREEN << curr->currentHash << RESET << "\n";
        cout << "    Txs (" << curr->transactionCount << "):\n";

        for (int i = 0; i < curr->transactionCount; i++)
        {
            const Transaction& t = curr->transactions[i];
            cout << "      - " << t.transactionID
                 << " [" << t.type << "] "
                 << t.sender << " -> " << t.receiver
                 << " | Event:" << t.eventID
                 << " | Ticket:#" << t.ticketID
                 << " | Amt:" << t.amount
                 << " | Fee:" << t.fee
                 << " | " << t.status << "\n";
        }
        cout << "\n";
        curr = curr->next;
    }
}

void tamperDemo()
{
    if (chain.genesis == nullptr)
    {
        cout << RED << "\n  Cannot run tamper demo: Blockchain is empty.\n" << RESET;
        return;
    }

    int targetNum;
    int attackChoice;

    cout << RED << BOLD << "\n  --- TAMPER ATTACK DEMO ---\n" << RESET;
    cout << "  Enter Block Number to tamper: ";
    cin >> targetNum;

    Block* target = chain.genesis;
    while (target != nullptr && target->blockNumber != targetNum)
    {
        target = target->next;
    }

    if (target == nullptr)
    {
        cout << RED << "\n  Block #" << targetNum << " not found.\n" << RESET;
        return;
    }

    cout << "  Choose tamper type:\n"
         << "    1. Modify transaction amount/fee (without rehashing)\n"
         << "    2. Corrupt previousHash link\n"
         << "    3. Corrupt currentHash\n"
         << "  Enter choice: ";
    cin >> attackChoice;

    if (attackChoice == 1)
    {
        if (target->transactionCount > 0)
        {
            target->transactions[0].amount += 5000.0;
            cout << YELLOW << "\n  Tampered Block #" << targetNum << " tx[0] amount (+5000 PKR).\n" << RESET;
        }
        else
        {
            target->nonce += 1;
            cout << YELLOW << "\n  Block #" << targetNum << " had 0 txs; altered nonce instead.\n" << RESET;
        }
    }
    else if (attackChoice == 2)
    {
        target->previousHash = "0000TAMPERED_PREV_HASH_0000";
        cout << YELLOW << "\n  Tampered Block #" << targetNum << " previousHash.\n" << RESET;
    }
    else if (attackChoice == 3)
    {
        target->currentHash = "FFFFTAMPERED_CURR_HASH_FFFF";
        cout << YELLOW << "\n  Tampered Block #" << targetNum << " currentHash.\n" << RESET;
    }
    else
    {
        cout << RED << "\n  Invalid tamper option.\n" << RESET;
        return;
    }

    cout << CYAN << "\n  Running verifyBlockchain() to detect tampering...\n" << RESET;
    verifyBlockchain();
}

void displaySummaryReport()
{
    double avgMiningTime = (totalBlocksMined > 0) ? (totalMiningTime / totalBlocksMined) : 0.0;
    double totalTicketSales = 0.0;

    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        for (int i = 0; i < curr->transactionCount; i++)
        {
            if (curr->transactions[i].type == "MINT" || curr->transactions[i].type == "RESALE")
            {
                totalTicketSales += curr->transactions[i].amount;
            }
        }
        curr = curr->next;
    }

    cout << CYAN << BOLD << "\n  +================================================================+\n";
    cout << "  |                SESSION ANALYTICS & SUMMARY REPORT              |\n";
    cout << "  +================================================================+\n" << RESET;
    cout << "    Total Blocks in Chain   : " << chain.blockCount << "\n";
    cout << "    Blocks Mined (Session)  : " << GREEN << totalBlocksMined << RESET << "\n";
    cout << "    Confirmed Transactions  : " << GREEN << totalTxConfirmed << RESET << "\n";
    cout << "    Rejected Transactions   : " << RED << totalTxRejected << RESET << "\n";
    cout << "    Pending in Mempool      : " << YELLOW << mempoolCount << RESET << "\n";
    cout << "    Registered Wallets      : " << walletCount << "\n";
    cout << "    Minted Tickets          : " << ticketCount << "\n";
    cout << "    Ticket Sales Volume     : " << GREEN << totalTicketSales << " PKR" << RESET << "\n";
    cout << "    Total Fees Collected    : " << YELLOW << totalFeesCollected << " PKR" << RESET << "\n";
    cout << "    Total Hash Attempts     : " << totalHashAttempts << "\n";
    cout << "    Avg Mining Time / Block : " << avgMiningTime << " sec\n";
    cout << CYAN << "  +================================================================+\n" << RESET;
}
