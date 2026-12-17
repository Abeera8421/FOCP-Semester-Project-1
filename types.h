#ifndef TYPES_H
#define TYPES_H

#include <cstdint>
#include <string>

// ---------------- REALISTIC NUST H-12 EVENT LIMITS ----------------
const int MAX_WALLETS      = 500;
const int MAX_TICKETS      = 500;
const int MAX_TRANSACTIONS = 1500;
const int MAX_EVENTS       = 10;
const int MAX_TX_PER_BLOCK = 10;

// Team NUST CMS IDs for Deterministic Seeding
const uint64_t CMS_ID_1 = 588618ULL; // Abdullah Anwar
const uint64_t CMS_ID_2 = 586533ULL; // Abeera Ahsan
const uint64_t CMS_ID_3 = 589529ULL; // Hooria Mansoor

// ---------------- TERMINAL COLORS (ANSI ESCAPE CODES) ----------------
const std::string RESET  = "\033[0m";
const std::string BOLD   = "\033[1m";
const std::string RED    = "\033[31m"; // Errors, Scalping & Double-Entry Alerts
const std::string GREEN  = "\033[32m"; // Success, Mined Blocks & VALID Passes
const std::string YELLOW = "\033[33m"; // Pending Mempool, Fees & Warnings
const std::string CYAN   = "\033[36m"; // Headers, Menu & Digital QR Pass

// ---------------- 6 PROCEDURAL STRUCTURES ----------------

// 1. Event Structure
struct Event
{
    int eventID;
    std::string eventName;
    double basePrice;
    int totalSupply;
    int mintedCount;
    std::string organizerID;
};

// 2. Ticket Structure (Includes QR Seal & Gate State)
struct Ticket
{
    int ticketID;
    int eventID;
    std::string ownerID;
    double originalPrice;
    std::string state;      // "VALID" or "USED"
    std::string qrPassSeal; // 16-char ARX hash encoded into the QR pass
};

// 3. Wallet Structure
struct Wallet
{
    std::string walletID;
    std::string ownerName;
    uint64_t privateKey;
    uint64_t publicKey;
    double balance;
    bool isPoAOrganizer; // True = Approved event organizer
};

// 4. Transaction Structure
struct Transaction
{
    std::string transactionID;
    std::string type; // "MINT", "RESALE", "CHECKIN", "COINBASE"
    std::string sender;
    std::string receiver;
    int eventID;
    int ticketID;
    double amount;
    double fee;
    long timestamp;
    std::string signature;
    std::string status; // "PENDING", "CONFIRMED", "REJECTED"
};

// 5. Block Structure (Singly-Linked Ledger Node)
struct Block
{
    int blockNumber;
    long timestamp;
    std::string previousHash;
    std::string currentHash;
    std::string merkleRoot;
    uint64_t nonce;
    int difficulty;
    Transaction transactions[MAX_TX_PER_BLOCK];
    int transactionCount;
    Block* next; // Required pointer link
};

// 6. Blockchain Structure
struct Blockchain
{
    Block* genesis;
    Block* latest;
    int blockCount;
    int difficulty;
    double miningReward;
};

// ---------------- GLOBAL STATE DECLARATIONS ----------------
extern Wallet wallets[MAX_WALLETS];
extern Transaction mempool[MAX_TRANSACTIONS];
extern Event events[MAX_EVENTS];
extern Ticket tickets[MAX_TICKETS];
extern Blockchain chain;

extern int walletCount;
extern int mempoolCount;
extern int eventCount;
extern int ticketCount;

// Session Statistics
extern int totalBlocksMined;
extern int totalTxConfirmed;
extern int totalTxRejected;
extern uint64_t totalHashAttempts;
extern double totalMiningTime;
extern double totalFeesCollected;

#endif // TYPES_H
