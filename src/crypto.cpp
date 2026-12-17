#include "crypto.h"
#include "state.h"
#include "tickets.h"
#include "ui.h"

#include <iostream>

using namespace std;

// 64-bit ARX (Add-Rotate-XOR) Hash Function -> 16-char hex string
string calculateHash(string data)
{
    uint64_t hash = 0x9E3779B97F4A7C15ULL ^ (CMS_ID_1 + CMS_ID_2 + CMS_ID_3);

    for (size_t i = 0; i < data.length(); i++)
    {
        uint64_t byteVal = static_cast<unsigned char>(data[i]);
        hash ^= byteVal + 0x9E3779B97F4A7C15ULL + (hash << 6) + (hash >> 2);
        // ARX mixing step: Add, Rotate, XOR
        hash += (byteVal * 0xBF58476D1CE4E5B9ULL);
        hash = (hash << 27) | (hash >> 37);
        hash ^= (hash >> 31);
    }

    // Finalization ARX avalanche rounds
    for (int round = 0; round < 3; round++)
    {
        hash += 0x94D049BB133111EBULL;
        hash = (hash << 31) | (hash >> 33);
        hash ^= (hash >> 27);
        hash *= 0xBF58476D1CE4E5B9ULL;
        hash ^= (hash >> 31);
    }

    const char hexDigits[] = "0123456789abcdef";
    string result(16, '0');
    for (int i = 15; i >= 0; i--)
    {
        result[i] = hexDigits[hash & 0xFULL];
        hash >>= 4;
    }
    return result;
}

// Helper to build a deterministic canonical string for transaction signing/hashing
string buildTxPayload(const Transaction& tx)
{
    long long amountCents = static_cast<long long>(tx.amount * 100.0 + 0.5);
    long long feeCents    = static_cast<long long>(tx.fee * 100.0 + 0.5);
    return tx.transactionID + "|" + tx.type + "|" + tx.sender + "|" + tx.receiver + "|" +
           to_string(tx.eventID) + "|" + to_string(tx.ticketID) + "|" +
           to_string(amountCents) + "|" + to_string(feeCents) + "|" + to_string(tx.timestamp);
}

// Sign transaction using sender's private key (derives public key binding)
string signTransaction(const Transaction& tx, uint64_t privKey)
{
    uint64_t teamSeed = (CMS_ID_1 ^ CMS_ID_2 ^ CMS_ID_3);
    uint64_t derivedPubKey = (privKey * 2654435761ULL) ^ teamSeed;
    return calculateHash(buildTxPayload(tx) + "|" + to_string(derivedPubKey));
}

// Verify transaction signature against the sender wallet's public key
bool verifySignature(const Transaction& tx)
{
    if (tx.type == "COINBASE" && tx.sender == "NETWORK")
    {
        return tx.signature == "MINING_REWARD" || tx.signature == "GENESIS_SEAL";
    }

    int senderIndex = findWallet(tx.sender);
    if (senderIndex == -1)
        return false;

    string expectedSig = calculateHash(buildTxPayload(tx) + "|" + to_string(wallets[senderIndex].publicKey));
    return tx.signature == expectedSig;
}

// Compute Merkle Root over an array of transactions
string calculateMerkleRoot(Transaction txs[], int count)
{
    if (count <= 0)
        return calculateHash("EMPTY_MERKLE");

    string level[MAX_TX_PER_BLOCK + 1];
    int currentCount = count;

    for (int i = 0; i < currentCount; i++)
    {
        level[i] = calculateHash(buildTxPayload(txs[i]) + "|" + txs[i].signature);
    }

    while (currentCount > 1)
    {
        if (currentCount % 2 != 0)
        {
            level[currentCount] = level[currentCount - 1];
            currentCount++;
        }

        int nextCount = 0;
        for (int i = 0; i < currentCount; i += 2)
        {
            level[nextCount++] = calculateHash(level[i] + level[i + 1]);
        }
        currentCount = nextCount;
    }

    return level[0];
}

// Demonstrate 1-bit Avalanche Effect of the 64-bit ARX Hash
void avalancheDemo()
{
    cout << CYAN << BOLD << "\n  --- 64-BIT ARX AVALANCHE EFFECT DEMO ---\n\n" << RESET;
    cout << "  Enter sample text (e.g., Ticket_1001_VALID): ";
    string original = readSafeText();

    if (original.empty())
        original = "TicketChain_2026";

    string modified = original;
    modified[0] ^= 0x01; // Flip exactly 1 bit in the first character

    string hash1 = calculateHash(original);
    string hash2 = calculateHash(modified);

    uint64_t val1 = stoull(hash1, nullptr, 16);
    uint64_t val2 = stoull(hash2, nullptr, 16);
    uint64_t diff = val1 ^ val2;

    int flippedBits = 0;
    for (int i = 0; i < 64; i++)
    {
        if ((diff >> i) & 1ULL)
            flippedBits++;
    }
    double percent = (flippedBits / 64.0) * 100.0;

    cout << "\n    Original Input : " << original << "\n";
    cout << "    1-Bit Flipped  : " << modified << "\n\n";
    cout << "    Hash 1 (64-bit): " << CYAN << hash1 << RESET << "\n";
    cout << "    Hash 2 (64-bit): " << YELLOW << hash2 << RESET << "\n\n";
    cout << "    Bits Changed   : " << GREEN << BOLD << flippedBits << " / 64 bits ("
         << percent << "%)" << RESET << "\n";
}
