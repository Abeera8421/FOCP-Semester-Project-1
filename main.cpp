#include <iostream>
#include <string>
#include <fstream>
#include <cstdint>
#include <ctime>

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
            continue;
        }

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

// =====================================================================
// [ABDULLAH] VERIFIER, CRYPTOGRAPHY, GENESIS & MERKLE ROOT
// =====================================================================

string calculateHash(string data) { /* TODO */ return "TEMP_HASH"; }
string signTransaction(const Transaction& tx, uint64_t privKey) { /* TODO */ return "TEMP_SIG"; }
bool verifySignature(const Transaction& tx) { /* TODO */ return true; }
string calculateMerkleRoot(Transaction txs[], int count) { /* TODO */ return "TEMP_MERKLE"; }
void initGenesisBlock() { /* TODO */ }
void verifyBlockchain() { /* TODO */ }
void avalancheDemo() { /* TODO */ }
void freeBlockchain() { /* TODO */ }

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

void displayWalletsAndTickets() { /* TODO */ }
void displayBlockchain() { /* TODO */ }
void tamperDemo() { /* TODO */ }
void displaySummaryReport() { /* TODO */ }
void saveBlockchain() { /* TODO */ }
void loadBlockchain() { /* TODO */ }
