#include <iostream>
#include <string>
#include <fstream>
#include <cstdint>
#include <ctime>
#include <cstdlib>

using namespace std;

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
const string RESET  = "\033[0m";
const string BOLD   = "\033[1m";
const string RED    = "\033[31m"; // Errors, Scalping & Double-Entry Alerts
const string GREEN  = "\033[32m"; // Success, Mined Blocks & VALID Passes
const string YELLOW = "\033[33m"; // Pending Mempool, Fees & Warnings
const string CYAN   = "\033[36m"; // Headers, Menu & Digital QR Pass

// ---------------- 6 PROCEDURAL STRUCTURES ----------------

// 1. Event Structure
struct Event
{
    int eventID;
    string eventName;
    double basePrice;
    int totalSupply;
    int mintedCount;
    string organizerID;
};

// 2. Ticket Structure (Includes QR Seal & Gate State)
struct Ticket
{
    int ticketID;
    int eventID;
    string ownerID;
    double originalPrice;
    string state;        // "VALID" or "USED"
    string qrPassSeal;   // 16-char ARX hash encoded into the QR pass
};

// 3. Wallet Structure
struct Wallet
{
    string walletID;
    string ownerName;
    uint64_t privateKey;
    uint64_t publicKey;
    double balance;
    bool isPoAOrganizer; // True = Approved event organizer
};

// 4. Transaction Structure
struct Transaction
{
    string transactionID;
    string type;         // "MINT", "RESALE", "CHECKIN", "COINBASE"
    string sender;
    string receiver;
    int eventID;
    int ticketID;
    double amount;
    double fee;
    long timestamp;
    string signature;
    string status;       // "PENDING", "CONFIRMED", "REJECTED"
};

// 5. Block Structure (Singly-Linked Ledger Node)
struct Block
{
    int blockNumber;
    long timestamp;
    string previousHash;
    string currentHash;
    string merkleRoot;
    uint64_t nonce;
    int difficulty;
    Transaction transactions[MAX_TX_PER_BLOCK];
    int transactionCount;
    Block* next;         // Required pointer link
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

// ---------------- GLOBAL STATE ----------------

Wallet wallets[MAX_WALLETS];
Transaction mempool[MAX_TRANSACTIONS];
Event events[MAX_EVENTS];
Ticket tickets[MAX_TICKETS];
Blockchain chain;

int walletCount = 0;
int mempoolCount = 0;
int eventCount = 0;
int ticketCount = 0;

// Session Statistics
int totalBlocksMined = 0;
int totalTxConfirmed = 0;
int totalTxRejected = 0;
uint64_t totalHashAttempts = 0;
double totalMiningTime = 0.0;
double totalFeesCollected = 0.0;

// ---------------- FUNCTION DECLARATIONS ----------------

// Menu & Input Helper
void showMenu();
string readSafeText();
void clearConsole();
void pauseConsole();

// [ABDULLAH] Verifier, Cryptography, Genesis & Merkle Root
string calculateHash(string data);
string signTransaction(const Transaction& tx, uint64_t privKey);
bool verifySignature(const Transaction& tx);
string calculateMerkleRoot(Transaction txs[], int count);
void initGenesisBlock();
void verifyBlockchain();
void avalancheDemo();
void freeBlockchain();

// [ABEERA] Smart Rules, Wallets, Events, QR Passes & Consensus
void createWallet();
int findWallet(string walletID);
void createEvent();
int findEvent(int eventID);
int findTicket(int ticketID);
void generateTicketQR();
void createTransaction();
bool validateTransaction(Transaction& tx);
void displayMempool();
void mineBlock();

// [HOORIA] Persistence, Explorer, Tamper Demo & Analytics
void displayWalletsAndTickets();
void displayBlockchain();
void tamperDemo();
void displaySummaryReport();
void saveBlockchain();
void loadBlockchain();

// ---------------- MAIN FUNCTION ----------------

int main()
{
    initGenesisBlock();
    loadBlockchain();

    int choice;

    do
    {
        showMenu();
        cout << BOLD << "  Enter your choice: " << RESET;
        if (!(cin >> choice))
        {
            cin.clear();
            cin.ignore(10000, '\n');
            clearConsole();
            cout << RED << "\n  Invalid input! Please enter a number from the menu.\n" << RESET;
            pauseConsole();
            clearConsole();
            continue;
        }
        cin.ignore(10000, '\n');
        clearConsole();

        switch (choice)
        {
            case 1:  createWallet(); break;
            case 2:  displayWalletsAndTickets(); break;
            case 3:  createEvent(); break;
            case 4:  createTransaction(); break;
            case 5:  displayMempool(); break;
            case 6:  mineBlock(); break;
            case 7:  generateTicketQR(); break;
            case 8:  displayBlockchain(); break;
            case 9:  verifyBlockchain(); break;
            case 10: tamperDemo(); break;
            case 11: avalancheDemo(); break;
            case 12: saveBlockchain(); break;
            case 0:
                saveBlockchain();
                displaySummaryReport();
                freeBlockchain();
                cout << CYAN << "\n  Exiting TicketChain System...\n\n" << RESET;
                break;
            default:
                cout << RED << "\n  Invalid choice! Please select a valid option.\n" << RESET;
        }

        if (choice != 0)
        {
            pauseConsole();
            clearConsole();
        }

    } while (choice != 0);

    return 0;
}

// ---------------- MENU & SHARED INPUT HELPER ----------------

void showMenu()
{
    cout << "\n\n";
    cout << CYAN << BOLD << "  +================================================================+\n";
    cout << "  |             TICKETCHAIN  |  NUST SEECS 2026 (BESE-26)          |\n";
    cout << "  +================================================================+\n" << RESET;
    cout << "\n";
    cout << CYAN << "    [ SETUP & PASSES ]\n" << RESET;
    cout << "      1.  Create Wallet\n";
    cout << "      2.  Display Wallets & Tickets\n";
    cout << "      3.  Create Event (PoA Organizer)\n";
    cout << "      7.  View Ticket QR Code\n";
    cout << "\n";
    cout << YELLOW << "    [ TRANSACTIONS & MINING ]\n" << RESET;
    cout << "      4.  Create Ticket Transaction (Mint / Resale / Gate Check-In)\n";
    cout << "      5.  View Mempool\n";
    cout << "      6.  Mine Block (Proof-of-Work)\n";
    cout << "\n";
    cout << GREEN << "    [ LEDGER, SECURITY & FILE ]\n" << RESET;
    cout << "      8.  Display Blockchain Explorer\n";
    cout << "      9.  Verify Blockchain\n";
    cout << "      10. Tamper Attack Demo\n";
    cout << "      11. 64-bit ARX Avalanche Demo\n";
    cout << "      12. Save Blockchain\n";
    cout << "\n";
    cout << RED << "      0.  Exit & Summary Report\n" << RESET;
    cout << "\n";
    cout << CYAN << "  +================================================================+\n" << RESET;
    cout << "\n";
}

// Reads multi-word text safely and replaces spaces with '_' for clean file saving
string readSafeText()
{
    string text;
    getline(cin >> ws, text);
    for (size_t i = 0; i < text.length(); i++)
    {
        if (text[i] == ' ')
            text[i] = '_';
    }
    return text;
}

// Clears the terminal screen across Windows and POSIX terminals
void clearConsole()
{
#ifdef _WIN32
    system("cls");
#else
    cout << "\033[2J\033[H" << flush;
#endif
}

// Pauses so the user can read output before refreshing back to the menu
void pauseConsole()
{
#ifdef _WIN32
    cout << CYAN << "\n  Press any key to continue..." << RESET << flush;
    system("pause > nul");
#else
    cout << CYAN << "\n  Press Enter to continue..." << RESET << flush;
    string line;
    getline(cin, line);
#endif
}

// =====================================================================
// [ABDULLAH] VERIFIER, CRYPTOGRAPHY, GENESIS & MERKLE ROOT
// =====================================================================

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

// Verify full blockchain integrity (links, Merkle roots, PoW hashes)
void verifyBlockchain()
{
    cout << CYAN << BOLD << "\n  --- BLOCKCHAIN INTEGRITY VERIFICATION ---\n\n" << RESET;

    if (chain.genesis == nullptr)
    {
        cout << RED << "  Error: Blockchain is empty (no Genesis block).\n" << RESET;
        return;
    }

    Block* curr = chain.genesis;
    Block* prev = nullptr;
    int expectedIndex = 0;
    bool allValid = true;

    while (curr != nullptr)
    {
        bool blockValid = true;
        string reason = "";

        if (curr->blockNumber != expectedIndex)
        {
            blockValid = false;
            reason += "Block number mismatch; ";
        }

        if (prev != nullptr && curr->previousHash != prev->currentHash)
        {
            blockValid = false;
            reason += "Previous hash link broken; ";
        }

        string expectedMerkle = calculateMerkleRoot(curr->transactions, curr->transactionCount);
        if (curr->merkleRoot != expectedMerkle)
        {
            blockValid = false;
            reason += "Merkle root mismatch (transaction tampered); ";
        }

        string header = to_string(curr->blockNumber) + "|" + to_string(curr->timestamp) + "|" +
                        curr->previousHash + "|" + curr->merkleRoot + "|" + to_string(curr->nonce);
        string expectedHash = calculateHash(header);
        if (curr->currentHash != expectedHash)
        {
            blockValid = false;
            reason += "Block hash mismatch; ";
        }

        string targetZeros(curr->difficulty, '0');
        if (curr->currentHash.substr(0, curr->difficulty) != targetZeros)
        {
            blockValid = false;
            reason += "PoW difficulty target not met; ";
        }

        if (blockValid)
        {
            cout << GREEN << "  [VALID]   " << RESET << "Block #" << curr->blockNumber
                 << " | Hash: " << CYAN << curr->currentHash << RESET << "\n";
        }
        else
        {
            allValid = false;
            cout << RED << BOLD << "  [INVALID] " << RESET << "Block #" << curr->blockNumber
                 << " | Reason: " << RED << reason << RESET << "\n";
        }

        prev = curr;
        curr = curr->next;
        expectedIndex++;
    }

    cout << "\n";
    if (allValid)
        cout << GREEN << BOLD << "  Result: Blockchain is 100% VALID and untampered (" << expectedIndex << " blocks).\n" << RESET;
    else
        cout << RED << BOLD << "  Result: ALERT! Blockchain integrity is COMPROMISED!\n" << RESET;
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

// =====================================================================
// [ABEERA] SMART RULES, WALLETS, EVENTS, QR PASSES & CONSENSUS
// =====================================================================

// 1. Search Helpers (Return array index if found, or -1 if not found)
int findWallet(string walletID)
{
    for (int i = 0; i < walletCount; i++)
    {
        if (wallets[i].walletID == walletID)
            return i;
    }
    return -1;
}

int findEvent(int eventID)
{
    for (int i = 0; i < eventCount; i++)
    {
        if (events[i].eventID == eventID)
            return i;
    }
    return -1;
}

int findTicket(int ticketID)
{
    for (int i = 0; i < ticketCount; i++)
    {
        if (tickets[i].ticketID == ticketID)
            return i;
    }
    return -1;
}

// 2. Create a Student or Event Organizer Wallet
void createWallet()
{
    if (walletCount >= MAX_WALLETS)
    {
        cout << RED << "\n  Cannot create wallet: Maximum wallet capacity reached.\n" << RESET;
        return;
    }

    Wallet newWallet;
    int organizerChoice;

    cout << "\n  Enter new Wallet ID (e.g., W1): ";
    cin >> newWallet.walletID;
    if (findWallet(newWallet.walletID) != -1)
    {
        cout << RED << "\n  Error: That Wallet ID already exists.\n" << RESET;
        return;
    }

    cout << "  Enter Owner Name: ";
    newWallet.ownerName = readSafeText();

    cout << "  Enter Starting Balance (PKR): ";
    cin >> newWallet.balance;
    if (newWallet.balance < 0)
    {
        cout << RED << "\n  Error: Starting balance cannot be negative.\n" << RESET;
        return;
    }

    cout << "  Is this wallet an approved Event Organizer? (1 = Yes, 0 = No): ";
    cin >> organizerChoice;
    newWallet.isPoAOrganizer = (organizerChoice == 1);

    // Create private and public keys seeded with our team roll numbers
    uint64_t teamSeed = (CMS_ID_1 ^ CMS_ID_2 ^ CMS_ID_3);
    newWallet.privateKey = 100000ULL + (walletCount + 1) * 7919ULL;
    newWallet.publicKey  = (newWallet.privateKey * 2654435761ULL) ^ teamSeed;

    wallets[walletCount] = newWallet;
    walletCount++;

    cout << GREEN << "\n  Success! Wallet '" << newWallet.walletID << "' created for "
         << newWallet.ownerName << " ("
         << (newWallet.isPoAOrganizer ? "Event Organizer" : "Student") << ").\n" << RESET;
}

// 3. Create an Official Event (Only Approved Organizers Allowed)
void createEvent()
{
    if (eventCount >= MAX_EVENTS)
    {
        cout << RED << "\n  Cannot create event: Maximum event limit reached.\n" << RESET;
        return;
    }

    string organizerID;
    cout << "\n  Enter Organizer Wallet ID: ";
    cin >> organizerID;

    int organizerIndex = findWallet(organizerID);
    if (organizerIndex == -1 || !wallets[organizerIndex].isPoAOrganizer)
    {
        cout << RED << "\n  Access Denied: Only approved Event Organizers can create events.\n" << RESET;
        return;
    }

    Event newEvent;
    newEvent.eventID     = eventCount + 1;
    newEvent.organizerID = organizerID;
    newEvent.mintedCount = 0;

    cout << "  Enter Event Name: ";
    newEvent.eventName = readSafeText();

    cout << "  Enter Official Ticket Price (PKR): ";
    cin >> newEvent.basePrice;

    cout << "  Enter Total Number of Seats: ";
    cin >> newEvent.totalSupply;

    if (newEvent.basePrice <= 0 || newEvent.totalSupply <= 0)
    {
        cout << RED << "\n  Error: Ticket price and seat count must be greater than zero.\n" << RESET;
        return;
    }

    events[eventCount] = newEvent;
    eventCount++;

    cout << GREEN << "\n  Success! Event #" << newEvent.eventID << " ('" << newEvent.eventName
         << "') is now live at " << newEvent.basePrice << " PKR per ticket.\n" << RESET;
}

// 4. Display a Ticket's ASCII QR Code Pass
void generateTicketQR()
{
    int ticketID;
    cout << "\n  Enter Ticket ID to view QR Pass: ";
    cin >> ticketID;

    int ticketIndex = findTicket(ticketID);
    if (ticketIndex == -1)
    {
        cout << RED << "\n  Error: Ticket #" << ticketID << " does not exist.\n" << RESET;
        return;
    }

    Ticket currentTicket = tickets[ticketIndex];
    string stateColor = (currentTicket.state == "VALID") ? GREEN : RED;

    cout << "\n";
    cout << CYAN << BOLD << "  +================================================+\n";
    cout << "  |              DIGITAL EVENT PASS                |\n";
    cout << "  +================================================+\n" << RESET;
    cout << "\n";
    cout << "    Ticket ID     : " << BOLD << "#" << currentTicket.ticketID << RESET
         << " (Event #" << currentTicket.eventID << ")\n";
    cout << "    Owner         : " << currentTicket.ownerID << "\n";
    cout << "    Status        : " << stateColor << BOLD << currentTicket.state << RESET << "\n";
    cout << "    Security Seal : " << YELLOW << currentTicket.qrPassSeal << RESET << "\n\n";

    // Draw an 8x8 visual QR code centered with clean indentation
    cout << CYAN << "                  +----------------+\n" << RESET;
    for (int row = 0; row < 8; row++)
    {
        cout << CYAN << "                  |" << RESET;
        for (int col = 0; col < 8; col++)
        {
            char letter = currentTicket.qrPassSeal[(row + col) % currentTicket.qrPassSeal.length()];
            if (letter % 2 == 0)
                cout << BOLD << "##" << RESET;
            else
                cout << "  ";
        }
        cout << CYAN << "|\n" << RESET;
    }
    cout << CYAN << "                  +----------------+\n\n";
    cout << BOLD << "  +================================================+\n" << RESET;
}

// 5. Create a Ticket Action (Issue New Ticket, Resell Ticket, or Scan at Gate)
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

// 6. Check Smart Rules (Organizer Permission, 1.2x Price Cap, One-Time Gate Entry)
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

// 7. Show All Pending Transactions in the Waiting List (Mempool)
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

// 8. Mine a New Block (Highest Fee First + Update Ownership & Balances)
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

// =====================================================================
// [HOORIA] PERSISTENCE, EXPLORER, TAMPER DEMO & ANALYTICS
// =====================================================================

const string DATA_FILE = "ticketchain_data.txt";

// 1. Display All Registered Wallets, Events & Issued Tickets
void displayWalletsAndTickets()
{
    cout << CYAN << BOLD << "\n  --- REGISTERED WALLETS (" << walletCount << ") ---\n\n" << RESET;
    if (walletCount == 0)
    {
        cout << "    No wallets created yet.\n";
    }
    else
    {
        for (int i = 0; i < walletCount; i++)
        {
            cout << "    " << BOLD << wallets[i].walletID << RESET
                 << " | Owner: " << wallets[i].ownerName
                 << " | Role: " << (wallets[i].isPoAOrganizer ? CYAN + string("PoA Organizer") : string("Student")) << RESET
                 << " | Balance: " << GREEN << wallets[i].balance << " PKR" << RESET
                 << " | PubKey: " << wallets[i].publicKey << "\n";
        }
    }

    cout << CYAN << BOLD << "\n  --- LIVE EVENTS (" << eventCount << ") ---\n\n" << RESET;
    if (eventCount == 0)
    {
        cout << "    No events created yet.\n";
    }
    else
    {
        for (int i = 0; i < eventCount; i++)
        {
            cout << "    Event #" << events[i].eventID << " | " << BOLD << events[i].eventName << RESET
                 << " | Organizer: " << events[i].organizerID
                 << " | Price: " << events[i].basePrice << " PKR"
                 << " | Minted: " << events[i].mintedCount << "/" << events[i].totalSupply << "\n";
        }
    }

    cout << CYAN << BOLD << "\n  --- ISSUED TICKETS (" << ticketCount << ") ---\n\n" << RESET;
    if (ticketCount == 0)
    {
        cout << "    No tickets minted yet.\n";
    }
    else
    {
        for (int i = 0; i < ticketCount; i++)
        {
            string stateColor = (tickets[i].state == "VALID") ? GREEN : RED;
            cout << "    Ticket #" << tickets[i].ticketID
                 << " | Event #" << tickets[i].eventID
                 << " | Owner: " << tickets[i].ownerID
                 << " | Face Value: " << tickets[i].originalPrice << " PKR"
                 << " | State: " << stateColor << BOLD << tickets[i].state << RESET
                 << " | Seal: " << YELLOW << tickets[i].qrPassSeal << RESET << "\n";
        }
    }
}

// 2. Display Full Blockchain Explorer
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

// 3. Demonstrate Tamper Attack & Detection (Non-destructive: restores data after demo)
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

// 4. Display Session Summary & Performance Analytics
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

// 5. Save Full State & Blockchain to File
void saveBlockchain()
{
    ofstream out(DATA_FILE);
    if (!out.is_open())
    {
        cout << RED << "\n  Error: Could not open '" << DATA_FILE << "' for saving.\n" << RESET;
        return;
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
    cout << GREEN << "\n  Blockchain & state saved successfully to '" << DATA_FILE << "'.\n" << RESET;
}

// 6. Load Full State & Blockchain from File
void loadBlockchain()
{
    ifstream in(DATA_FILE);
    if (!in.is_open())
        return;

    int savedBlocksMined = 0, savedTxConfirmed = 0, savedTxRejected = 0;
    uint64_t savedHashAttempts = 0;
    double savedMiningTime = 0.0, savedFeesCollected = 0.0;

    if (!(in >> savedBlocksMined >> savedTxConfirmed >> savedTxRejected
             >> savedHashAttempts >> savedMiningTime >> savedFeesCollected))
    {
        in.close();
        return;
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
    cout << GREEN << "\n  Loaded saved blockchain (" << chain.blockCount << " blocks) from '" << DATA_FILE << "'.\n" << RESET;
}
