#include "blockchain.h"
#include "crypto.h"
#include "state.h"
#include "types.h"

#include <ctime>
#include <iostream>

using namespace std;

// Backup variables used by Option 13 (Manual Tamper) and Option 14 (Restore Block)
int tamperedBlockNum    = -1;
int tamperedTxIndex     = -1;
string originalReceiver = "";
double originalAmount   = 0.0;

// Walks the singly-linked list to find a Block node by its blockNumber
static Block* findBlockByNumber(int blockNum)
{
    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        if (curr->blockNumber == blockNum)
            return curr;
        curr = curr->next;
    }
    return nullptr;
}

// ---------------- GENESIS BLOCK & MEMORY CLEANUP ----------------

// Creates and mines Block #0 containing team name, member names, and message
void initGenesisBlock()
{
    chain.genesis      = nullptr;
    chain.latest       = nullptr;
    chain.blockCount   = 0;
    chain.difficulty   = 3;
    chain.miningReward = 50.0;

    Block* genesisBlock = new Block();
    genesisBlock->blockNumber      = 0;
    genesisBlock->timestamp        = time(nullptr);
    genesisBlock->previousHash     = "0000000000000000";
    genesisBlock->nonce            = 0;
    genesisBlock->difficulty       = chain.difficulty;
    genesisBlock->transactionCount = 1;
    genesisBlock->next             = nullptr;

    // Rubric Requirement: Genesis block contains team name, member names, and message
    genesisBlock->transactions[0] = {
        "TX-GENESIS-0",
        "COINBASE",
        "NETWORK",
        "ENTRYX|Abdullah_Anwar,Abeera_Ahsan,Hooria_Mansoor|NUST_SEECS_Fair_Ticketing",
        0, 0, 0.0, 0.0, genesisBlock->timestamp, "GENESIS_SEAL", "CONFIRMED"
    };

    genesisBlock->merkleRoot = calculateMerkleRoot(genesisBlock->transactions, genesisBlock->transactionCount);

    string targetZeros(genesisBlock->difficulty, '0');
    while (true)
    {
        string header = to_string(genesisBlock->blockNumber) + "|" + to_string(genesisBlock->timestamp) + "|" +
                        genesisBlock->previousHash + "|" + genesisBlock->merkleRoot + "|" + to_string(genesisBlock->nonce);
        genesisBlock->currentHash = calculateHash(header);
        if (genesisBlock->currentHash.substr(0, genesisBlock->difficulty) == targetZeros)
            break;
        genesisBlock->nonce++;
    }

    chain.genesis    = genesisBlock;
    chain.latest     = genesisBlock;
    chain.blockCount = 1;
}

// Frees all heap-allocated Block nodes in the linked list before exiting
void freeBlockchain()
{
    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        Block* nextNode = curr->next;
        delete curr;
        curr = nextNode;
    }
    chain.genesis    = nullptr;
    chain.latest     = nullptr;
    chain.blockCount = 0;
}

// ---------------- 6-POINT INTEGRITY VERIFIER ----------------

// Audits every block across rubric checks (a)-(f):
// (a) block hash, (b) previousHash link, (c) PoW target, (d) Merkle root,
// (e) transaction signatures, and (f) no negative balance / no double-spend.
VerifyResult verifyBlockchainCore()
{
    VerifyResult res{false, false, 0, {}};
    if (chain.genesis == nullptr)
        return res;

    res.hasGenesis = true;
    res.allValid   = true;

    // Check (f1): Verify no wallet balance has gone negative
    bool anyNegativeBalance = false;
    for (int w = 0; w < walletCount; w++)
    {
        if (wallets[w].balance < -0.0001)
        {
            anyNegativeBalance = true;
            break;
        }
    }

    // Check (f2): Track tickets across blocks to detect double-mint or double-checkin
    int seenTicketIDs[MAX_TICKETS];
    bool ticketUsed[MAX_TICKETS];
    int seenCount = 0;

    Block* curr = chain.genesis;
    Block* prev = nullptr;
    int expectedIndex = 0;

    while (curr != nullptr)
    {
        BlockCheckResult check;
        check.blockNumber   = curr->blockNumber;
        check.hash          = curr->currentHash;
        check.numberValid   = (curr->blockNumber == expectedIndex);
        check.prevHashValid = (prev == nullptr) || (curr->previousHash == prev->currentHash);
        check.merkleValid   = (curr->merkleRoot == calculateMerkleRoot(curr->transactions, curr->transactionCount));

        string header = to_string(curr->blockNumber) + "|" + to_string(curr->timestamp) + "|" +
                        curr->previousHash + "|" + curr->merkleRoot + "|" + to_string(curr->nonce);
        check.hashValid = (curr->currentHash == calculateHash(header));

        string targetZeros(curr->difficulty, '0');
        check.powValid = (curr->currentHash.size() >= static_cast<size_t>(curr->difficulty) &&
                          curr->currentHash.substr(0, curr->difficulty) == targetZeros);

        check.signaturesValid = true;
        bool doubleSpendDetected = false;

        for (int i = 0; i < curr->transactionCount; i++)
        {
            const Transaction& tx = curr->transactions[i];
            if (!verifySignature(tx))
                check.signaturesValid = false;

            if (tx.type == "MINT")
            {
                for (int s = 0; s < seenCount; s++)
                {
                    if (seenTicketIDs[s] == tx.ticketID)
                        doubleSpendDetected = true;
                }
                if (seenCount < MAX_TICKETS)
                {
                    seenTicketIDs[seenCount] = tx.ticketID;
                    ticketUsed[seenCount]    = false;
                    seenCount++;
                }
            }
            else if (tx.type == "CHECKIN")
            {
                for (int s = 0; s < seenCount; s++)
                {
                    if (seenTicketIDs[s] == tx.ticketID)
                    {
                        if (ticketUsed[s])
                            doubleSpendDetected = true;
                        ticketUsed[s] = true;
                    }
                }
            }
        }

        check.reason = "";
        if (!check.numberValid)     check.reason += "Block number mismatch; ";
        if (!check.prevHashValid)   check.reason += "Previous hash link broken; ";
        if (!check.merkleValid)     check.reason += "Merkle root mismatch (transaction tampered); ";
        if (!check.hashValid)       check.reason += "Block hash mismatch; ";
        if (!check.powValid)        check.reason += "PoW difficulty target not met; ";
        if (!check.signaturesValid) check.reason += "Invalid transaction signature; ";
        if (anyNegativeBalance)     check.reason += "Negative wallet balance detected; ";
        if (doubleSpendDetected)    check.reason += "Double-spend / duplicate ticket usage detected; ";

        check.valid = check.numberValid && check.prevHashValid && check.merkleValid &&
                      check.hashValid && check.powValid && check.signaturesValid &&
                      !anyNegativeBalance && !doubleSpendDetected;
        if (!check.valid)
            res.allValid = false;

        res.blocks.push_back(check);
        prev = curr;
        curr = curr->next;
        expectedIndex++;
    }

    res.totalBlocks = expectedIndex;
    return res;
}

void verifyBlockchain()
{
    cout << CYAN << BOLD << "\n  --- BLOCKCHAIN INTEGRITY VERIFICATION ---\n\n" << RESET;

    VerifyResult res = verifyBlockchainCore();
    if (!res.hasGenesis)
    {
        cout << RED << "  Error: Blockchain is empty (no Genesis block).\n" << RESET;
        return;
    }

    for (const BlockCheckResult& b : res.blocks)
    {
        if (b.valid)
            cout << GREEN << "  [VALID]   " << RESET << "Block #" << b.blockNumber << " | Hash: " << CYAN << b.hash << RESET << "\n";
        else
            cout << RED << BOLD << "  [INVALID] " << RESET << "Block #" << b.blockNumber << " | Reason: " << RED << b.reason << RESET << "\n";
    }

    cout << "\n";
    if (res.allValid)
        cout << GREEN << BOLD << "  Result: Blockchain is 100% VALID and untampered (" << res.totalBlocks << " blocks).\n" << RESET;
    else
        cout << RED << BOLD << "  Result: ALERT! Blockchain integrity is COMPROMISED!\n" << RESET;
}

// ---------------- EXPLORER, TAMPER SUITE & ANALYTICS ----------------

void displayBlockchain()
{
    cout << CYAN << BOLD << "\n  ================ BLOCKCHAIN EXPLORER (" << chain.blockCount << " Blocks) ================\n" << RESET;
    Block* curr = chain.genesis;

    while (curr != nullptr)
    {
        cout << "\n  " << GREEN << BOLD << "[ BLOCK #" << curr->blockNumber << " ]" << RESET
             << " | Timestamp: " << curr->timestamp
             << " | Nonce: " << curr->nonce
             << " | Difficulty: " << curr->difficulty << "\n"
             << "    Prev Hash   : " << curr->previousHash << "\n"
             << "    Merkle Root : " << YELLOW << curr->merkleRoot << RESET << "\n"
             << "    Block Hash  : " << CYAN << curr->currentHash << RESET << "\n"
             << "    Transactions (" << curr->transactionCount << "):\n";

        for (int i = 0; i < curr->transactionCount; i++)
        {
            const Transaction& tx = curr->transactions[i];
            cout << "      - " << tx.transactionID << " [" << tx.type << "] "
                 << tx.sender << " -> " << tx.receiver
                 << " | Ticket #" << tx.ticketID
                 << " | Amt: " << tx.amount << " PKR"
                 << " | Fee: " << tx.fee << " PKR"
                 << " | Status: " << GREEN << tx.status << RESET << "\n";
        }
        curr = curr->next;
    }
    cout << CYAN << BOLD << "\n  ====================================================================\n" << RESET;
}

// Option 10: Automatic tamper demonstration that detects fraud and auto-restores
void tamperDemo()
{
    cout << RED << BOLD << "\n  --- AUTOMATIC TAMPER ATTACK & IMMUTABILITY DEMO ---\n\n" << RESET;
    if (chain.genesis == nullptr)
    {
        cout << RED << "  Blockchain is empty.\n" << RESET;
        return;
    }

    Block* targetBlock = (chain.genesis->next != nullptr) ? chain.genesis->next : chain.genesis;
    int txIdx = (targetBlock->transactionCount > 1) ? 1 : 0;

    double savedAmount   = targetBlock->transactions[txIdx].amount;
    string savedReceiver = targetBlock->transactions[txIdx].receiver;

    cout << YELLOW << "  [1] Injecting tamper into Block #" << targetBlock->blockNumber
         << ", Transaction " << targetBlock->transactions[txIdx].transactionID << "...\n" << RESET
         << "      Changing receiver '" << savedReceiver << "' -> 'ATTACKER_WALLET' and amount "
         << savedAmount << " -> 999999.0 PKR\n";

    targetBlock->transactions[txIdx].receiver = "ATTACKER_WALLET";
    targetBlock->transactions[txIdx].amount   = 999999.0;

    cout << YELLOW << "\n  [2] Running Blockchain Verifier on tampered ledger...\n" << RESET;
    verifyBlockchain();

    targetBlock->transactions[txIdx].receiver = savedReceiver;
    targetBlock->transactions[txIdx].amount   = savedAmount;
    cout << GREEN << "\n  [3] Tampered fields auto-restored for continued session.\n" << RESET;
}

// Option 13: Lets the user manually modify a transaction inside any block
void manualTamperBlock()
{
    cout << RED << BOLD << "\n  --- MANUAL TAMPER BLOCK ---\n\n" << RESET;

    if (tamperedBlockNum != -1)
    {
        cout << YELLOW << "  Block #" << tamperedBlockNum << " is already tampered! Run Option 14 first to restore it.\n" << RESET;
        return;
    }

    int blockNum = 0;
    cout << "  Enter Block Number to tamper (0 to " << (chain.blockCount - 1) << "): ";
    if (!(cin >> blockNum))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "  Invalid Block Number.\n" << RESET;
        return;
    }

    Block* targetBlock = findBlockByNumber(blockNum);
    if (targetBlock == nullptr || targetBlock->transactionCount == 0)
    {
        cin.ignore(10000, '\n');
        cout << RED << "  Block not found or has no transactions.\n" << RESET;
        return;
    }

    cout << "\n  Transactions in Block #" << blockNum << ":\n";
    for (int i = 0; i < targetBlock->transactionCount; i++)
    {
        cout << "    " << i << ". " << targetBlock->transactions[i].transactionID
             << " | Receiver: " << targetBlock->transactions[i].receiver
             << " | Amount: " << targetBlock->transactions[i].amount << " PKR\n";
    }

    int txIndex = 0;
    cout << "\n  Enter Transaction Number to modify (0 to " << (targetBlock->transactionCount - 1) << "): ";
    if (!(cin >> txIndex) || txIndex < 0 || txIndex >= targetBlock->transactionCount)
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "  Invalid Transaction Number.\n" << RESET;
        return;
    }

    string fakeReceiver;
    double fakeAmount = 0.0;
    cout << "  Enter Fake Receiver ID: ";
    cin >> fakeReceiver;
    cout << "  Enter Fake Amount (PKR): ";
    if (!(cin >> fakeAmount))
    {
        cin.clear();
        cin.ignore(10000, '\n');
        cout << RED << "  Invalid Amount entered.\n" << RESET;
        return;
    }
    cin.ignore(10000, '\n');

    tamperedBlockNum = blockNum;
    tamperedTxIndex  = txIndex;
    originalReceiver = targetBlock->transactions[txIndex].receiver;
    originalAmount   = targetBlock->transactions[txIndex].amount;

    targetBlock->transactions[txIndex].receiver = fakeReceiver;
    targetBlock->transactions[txIndex].amount   = fakeAmount;

    cout << RED << BOLD << "\n  Block #" << blockNum << " has been tampered!\n" << RESET
         << "  -> Run Option 9 (Verify Blockchain) to see the alert.\n"
         << "  -> Run Option 14 (Restore Tampered Block) to fix it.\n";
}

// Option 14: Restores the backed-up transaction fields from Option 13
void restoreTamperedBlock()
{
    cout << CYAN << BOLD << "\n  --- RESTORE TAMPERED BLOCK ---\n\n" << RESET;

    if (tamperedBlockNum == -1)
    {
        cout << YELLOW << "  Nothing to restore—no block has been tampered.\n" << RESET;
        return;
    }

    Block* targetBlock = findBlockByNumber(tamperedBlockNum);
    if (targetBlock != nullptr)
    {
        targetBlock->transactions[tamperedTxIndex].receiver = originalReceiver;
        targetBlock->transactions[tamperedTxIndex].amount   = originalAmount;
    }

    tamperedBlockNum = -1;
    tamperedTxIndex  = -1;

    cout << GREEN << BOLD << "  Success! Block restored to its original state.\n" << RESET
         << "  -> Run Option 9 (Verify Blockchain) to confirm everything is VALID again.\n";
}

// Prints session summary including Average Mining Time & Richest Wallet (Rubric Page 2)
void displaySummaryReport()
{
    string richestInfo = "None";
    if (walletCount > 0)
    {
        int bestIdx = 0;
        for (int i = 1; i < walletCount; i++)
        {
            if (wallets[i].balance > wallets[bestIdx].balance)
                bestIdx = i;
        }
        richestInfo = wallets[bestIdx].walletID + " (" + wallets[bestIdx].ownerName + " - " +
                      to_string(wallets[bestIdx].balance) + " PKR)";
    }

    double avgMiningTime = (totalBlocksMined > 0) ? (totalMiningTime / totalBlocksMined) : 0.0;

    cout << CYAN << BOLD << "\n  ================ ENTRYX SESSION SUMMARY REPORT ================\n\n" << RESET
         << "    Total Blocks in Chain  : " << chain.blockCount << "\n"
         << "    Blocks Mined (Session) : " << totalBlocksMined << "\n"
         << "    Transactions Confirmed : " << GREEN << totalTxConfirmed << RESET << "\n"
         << "    Transactions Rejected  : " << RED << totalTxRejected << RESET << "\n"
         << "    Pending in Mempool     : " << YELLOW << mempoolCount << RESET << "\n"
         << "    Registered Wallets     : " << walletCount << "\n"
         << "    Richest Wallet         : " << GREEN << BOLD << richestInfo << RESET << "\n"
         << "    Live Events            : " << eventCount << "\n"
         << "    Issued Tickets         : " << ticketCount << "\n"
         << "    Total Fees Collected   : " << GREEN << totalFeesCollected << " PKR" << RESET << "\n"
         << "    Total PoW Hash Attempts: " << totalHashAttempts << "\n"
         << "    Total Mining Time      : " << totalMiningTime << " sec\n"
         << "    Average Mining Time    : " << avgMiningTime << " sec/block\n";

    if (totalMiningTime > 0.0)
        cout << "    Avg. Mining Hashrate   : " << (totalHashAttempts / totalMiningTime) << " H/s\n";

    cout << CYAN << BOLD << "\n  ===============================================================\n" << RESET;
}
