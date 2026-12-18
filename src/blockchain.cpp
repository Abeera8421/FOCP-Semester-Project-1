#include "blockchain.h"
#include "crypto.h"
#include "state.h"
#include "types.h"

#include <ctime>
#include <iostream>

using namespace std;

// Initialize Blockchain with Block #0 (Genesis Block)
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

    genesisBlock->transactions[0] = {
        "TX-GENESIS-0", "COINBASE", "NETWORK", "GENESIS",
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

// Verify full blockchain integrity (6-point check per block)
VerifyResult verifyBlockchainCore()
{
    VerifyResult res{false, false, 0, {}};
    if (chain.genesis == nullptr)
        return res;

    res.hasGenesis = true;
    res.allValid   = true;

    Block* curr = chain.genesis;
    Block* prev = nullptr;
    int expectedIndex = 0;

    while (curr != nullptr)
    {
        BlockCheckResult check;
        check.blockNumber     = curr->blockNumber;
        check.hash            = curr->currentHash;
        check.numberValid     = (curr->blockNumber == expectedIndex);
        check.prevHashValid   = (prev == nullptr) || (curr->previousHash == prev->currentHash);

        string expectedMerkle = calculateMerkleRoot(curr->transactions, curr->transactionCount);
        check.merkleValid     = (curr->merkleRoot == expectedMerkle);

        string header = to_string(curr->blockNumber) + "|" + to_string(curr->timestamp) + "|" +
                        curr->previousHash + "|" + curr->merkleRoot + "|" + to_string(curr->nonce);
        string expectedHash   = calculateHash(header);
        check.hashValid       = (curr->currentHash == expectedHash);

        string targetZeros(curr->difficulty, '0');
        check.powValid        = (curr->currentHash.size() >= static_cast<size_t>(curr->difficulty) &&
                                 curr->currentHash.substr(0, curr->difficulty) == targetZeros);

        check.signaturesValid = true;
        for (int i = 0; i < curr->transactionCount; i++)
        {
            if (!verifySignature(curr->transactions[i]))
            {
                check.signaturesValid = false;
                break;
            }
        }

        check.reason = "";
        if (!check.numberValid)     check.reason += "Block number mismatch; ";
        if (!check.prevHashValid)   check.reason += "Previous hash link broken; ";
        if (!check.merkleValid)     check.reason += "Merkle root mismatch (transaction tampered); ";
        if (!check.hashValid)       check.reason += "Block hash mismatch; ";
        if (!check.powValid)        check.reason += "PoW difficulty target not met; ";
        if (!check.signaturesValid) check.reason += "Invalid transaction signature; ";

        check.valid = check.numberValid && check.prevHashValid && check.merkleValid &&
                      check.hashValid && check.powValid && check.signaturesValid;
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
        {
            cout << GREEN << "  [VALID]   " << RESET << "Block #" << b.blockNumber
                 << " | Hash: " << CYAN << b.hash << RESET << "\n";
        }
        else
        {
            cout << RED << BOLD << "  [INVALID] " << RESET << "Block #" << b.blockNumber
                 << " | Reason: " << RED << b.reason << RESET << "\n";
        }
    }

    cout << "\n";
    if (res.allValid)
        cout << GREEN << BOLD << "  Result: Blockchain is 100% VALID and untampered (" << res.totalBlocks << " blocks).\n" << RESET;
    else
        cout << RED << BOLD << "  Result: ALERT! Blockchain integrity is COMPROMISED!\n" << RESET;
}

// Free all dynamically allocated Block nodes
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

// Display Full Blockchain Explorer
void displayBlockchain()
{
    cout << CYAN << BOLD << "\n  ================ BLOCKCHAIN EXPLORER (" << chain.blockCount << " Blocks) ================\n" << RESET;
    Block* curr = chain.genesis;
    while (curr != nullptr)
    {
        cout << "\n  " << GREEN << BOLD << "[ BLOCK #" << curr->blockNumber << " ]" << RESET
             << " | Timestamp: " << curr->timestamp
             << " | Nonce: " << curr->nonce
             << " | Difficulty: " << curr->difficulty << "\n";
        cout << "    Prev Hash   : " << curr->previousHash << "\n";
        cout << "    Merkle Root : " << YELLOW << curr->merkleRoot << RESET << "\n";
        cout << "    Block Hash  : " << CYAN << curr->currentHash << RESET << "\n";
        cout << "    Transactions (" << curr->transactionCount << "):\n";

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

// Demonstrate Tamper Attack & Detection (Non-destructive: restores data after demo)
void tamperDemo()
{
    cout << RED << BOLD << "\n  --- TAMPER ATTACK & IMMUTABILITY DEMO ---\n\n" << RESET;
    if (chain.genesis == nullptr)
    {
        cout << RED << "  Blockchain is empty.\n" << RESET;
        return;
    }

    // Prefer tampering a mined block if available; otherwise tamper Genesis
    Block* targetBlock = (chain.genesis->next != nullptr) ? chain.genesis->next : chain.genesis;
    int txIdx = (targetBlock->transactionCount > 1) ? 1 : 0;

    double originalAmount = targetBlock->transactions[txIdx].amount;
    string originalReceiver = targetBlock->transactions[txIdx].receiver;

    cout << YELLOW << "  [1] Injecting tamper into Block #" << targetBlock->blockNumber
         << ", Transaction " << targetBlock->transactions[txIdx].transactionID << "...\n" << RESET;
    cout << "      Changing receiver '" << originalReceiver << "' -> 'ATTACKER_WALLET' and amount "
         << originalAmount << " -> 999999.0 PKR\n";

    targetBlock->transactions[txIdx].receiver = "ATTACKER_WALLET";
    targetBlock->transactions[txIdx].amount   = 999999.0;

    cout << YELLOW << "\n  [2] Running Blockchain Verifier on tampered ledger...\n" << RESET;
    verifyBlockchain();

    // Restore original data so the live session remains intact
    targetBlock->transactions[txIdx].receiver = originalReceiver;
    targetBlock->transactions[txIdx].amount   = originalAmount;
    cout << GREEN << "\n  [3] Tampered fields restored to original state for continued session.\n" << RESET;
}

// Display Session Summary & Performance Analytics
void displaySummaryReport()
{
    cout << CYAN << BOLD << "\n  ================ TICKETCHAIN SUMMARY REPORT ================\n\n" << RESET;
    cout << "    Total Blocks in Chain  : " << chain.blockCount << "\n";
    cout << "    Blocks Mined (Session) : " << totalBlocksMined << "\n";
    cout << "    Transactions Confirmed : " << GREEN << totalTxConfirmed << RESET << "\n";
    cout << "    Transactions Rejected  : " << RED << totalTxRejected << RESET << "\n";
    cout << "    Pending in Mempool     : " << YELLOW << mempoolCount << RESET << "\n";
    cout << "    Registered Wallets     : " << walletCount << "\n";
    cout << "    Live Events            : " << eventCount << "\n";
    cout << "    Issued Tickets         : " << ticketCount << "\n";
    cout << "    Total Fees Collected   : " << GREEN << totalFeesCollected << " PKR" << RESET << "\n";
    cout << "    Total PoW Hash Attempts: " << totalHashAttempts << "\n";
    cout << "    Total Mining Time      : " << totalMiningTime << " sec\n";
    if (totalMiningTime > 0.0)
    {
        cout << "    Avg. Mining Hashrate   : " << (totalHashAttempts / totalMiningTime) << " H/s\n";
    }
    cout << CYAN << BOLD << "\n  ============================================================\n" << RESET;
}
