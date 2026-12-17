#ifndef CRYPTO_H
#define CRYPTO_H

#include <cstdint>
#include <string>
#include "types.h"

// Cryptography, Hashing, Signing & Merkle Root
std::string calculateHash(std::string data);
std::string buildTxPayload(const Transaction& tx);
std::string signTransaction(const Transaction& tx, uint64_t privKey);
bool verifySignature(const Transaction& tx);
std::string calculateMerkleRoot(Transaction txs[], int count);
void avalancheDemo();

#endif // CRYPTO_H
