#ifndef BLOCKCHAIN_H
#define BLOCKCHAIN_H

#include <string>
#include <vector>

struct BlockCheckResult
{
    int blockNumber;
    std::string hash;
    bool valid;
    bool numberValid;
    bool prevHashValid;
    bool merkleValid;
    bool hashValid;
    bool powValid;
    bool signaturesValid;
    std::string reason;
};

struct VerifyResult
{
    bool hasGenesis;
    bool allValid;
    int totalBlocks;
    std::vector<BlockCheckResult> blocks;
};

// Blockchain Lifecycle, Verification, Explorer, Tamper Demo & Analytics
void initGenesisBlock();
VerifyResult verifyBlockchainCore();
void verifyBlockchain();
void freeBlockchain();
void displayBlockchain();
void tamperDemo();
void manualTamperBlock();
void restoreTamperedBlock();
void displaySummaryReport();

#endif // BLOCKCHAIN_H
