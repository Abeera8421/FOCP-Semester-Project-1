# TicketChain — Blockchain Ticketing System

## Build & Run

Compile with `g++` (C++17):

```powershell
g++ -Wall -Wextra -std=c++17 -Iinclude -Ivendor src/main.cpp src/state.cpp src/ui.cpp src/crypto.cpp src/tickets.cpp src/transactions.cpp src/blockchain.cpp src/persistence.cpp src/server.cpp -o ticketchain.exe -lws2_32
```

Run the application:

```powershell
.\ticketchain.exe
```

---

**NUST SEECS 2026 (BESE-26) | FOCP Semester Project 1**

TicketChain is a procedural C++ console blockchain application designed to secure event tickets against counterfeiting, scalping, and double-entry. It combines a singly-linked Proof-of-Work (PoW) ledger, a custom 64-bit ARX hash function, Merkle root verification, deterministic wallet key derivation, Proof-of-Authority (PoA) event creation, and file-based persistence.

**Team Members (CMS IDs used for deterministic seeding):**
- **Abdullah Anwar** (`588618`) — Cryptography, Genesis Block, Merkle Root & Verifier
- **Abeera Ahsan** (`586533`) — Smart Rules, Wallets, Events, QR Passes & PoW Mining
- **Hooria Mansoor** (`589529`) — Ledger Explorer, Tamper Demo, Analytics & Persistence

---

## Repository Structure

```text
FOCP-Semester-Project-1/
├── include/               # Header files (.h)
│   ├── types.h            # Shared constants, ANSI colors, 6 core structs & extern globals
│   ├── ui.h               # CLI menu & console/input helper declarations
│   ├── crypto.h           # 64-bit ARX hash, signing, Merkle root & avalanche demo
│   ├── tickets.h          # Wallets, PoA events, QR passes & lookup helpers
│   ├── transactions.h     # Transaction creation, smart rules, mempool & PoW mining
│   ├── blockchain.h       # Genesis, verification, explorer, tamper demo & summary report
│   └── persistence.h      # File-based state & blockchain save/load
├── src/                   # Source files (.cpp)
│   ├── main.cpp           # Application entry point & interactive menu loop
│   ├── state.cpp          # Global state & session statistics definitions
│   ├── ui.cpp             # CLI menu & cross-platform console/input helpers
│   ├── crypto.cpp         # 64-bit ARX hash, signing, Merkle root & avalanche demo
│   ├── tickets.cpp        # Wallets, PoA events, QR passes & display helpers
│   ├── transactions.cpp   # Transaction creation, smart rules, mempool & PoW mining
│   ├── blockchain.cpp     # Genesis, verification, explorer, tamper demo & summary report
│   └── persistence.cpp    # File-based state & blockchain save/load
├── ticketchain_data.txt   # Auto-generated persistence file (created on save/exit)
├── README.md              # Project documentation
└── LICENSE                # Repository license
```

---

## Code Structure & Data Models

The codebase is modularized into separate header (`.h`) and source (`.cpp`) files by responsibility, organized around **6 core `struct` definitions**, fixed-capacity global arrays, and a singly-linked `Block` chain.

### System Limits & Constants
| Constant | Value | Purpose |
| :--- | :--- | :--- |
| `MAX_WALLETS` | `500` | Maximum registered student/organizer wallets |
| `MAX_TICKETS` | `500` | Maximum issued tickets |
| `MAX_TRANSACTIONS` | `1500` | Mempool (pending transaction) capacity |
| `MAX_EVENTS` | `10` | Maximum concurrent events |
| `MAX_TX_PER_BLOCK` | `10` | Maximum transactions packed per block (including `COINBASE`) |

### Core Structures
1. **`Event`** — Stores `eventID`, `eventName`, `basePrice`, `totalSupply`, `mintedCount`, and `organizerID`.
2. **`Ticket`** — Stores `ticketID`, `eventID`, `ownerID`, `originalPrice`, `state` (`"VALID"` or `"USED"`), and `qrPassSeal` (16-char ARX hash).
3. **`Wallet`** — Stores `walletID`, `ownerName`, `privateKey`, `publicKey`, `balance` (PKR), and `isPoAOrganizer` (`true` for approved organizers).
4. **`Transaction`** — Stores `transactionID`, `type` (`"MINT"`, `"RESALE"`, `"CHECKIN"`, `"COINBASE"`), `sender`, `receiver`, `eventID`, `ticketID`, `amount`, `fee`, `timestamp`, `signature`, and `status` (`"PENDING"`, `"CONFIRMED"`, `"REJECTED"`).
5. **`Block`** — Singly-linked ledger node storing `blockNumber`, `timestamp`, `previousHash`, `currentHash`, `merkleRoot`, `nonce`, `difficulty`, `transactions[MAX_TX_PER_BLOCK]`, `transactionCount`, and `Block* next`.
6. **`Blockchain`** — Tracks `Block* genesis`, `Block* latest`, `blockCount`, `difficulty` (default `3`), and `miningReward` (default `50.0` PKR).

---

## Function Reference & How Each Works

### 1. Menu & Console Helpers
| Function | Description & Working |
| :--- | :--- |
| `main()` | Initializes the Genesis block, loads saved state from `ticketchain_data.txt` if present, runs the interactive menu loop, clears/pauses the console between actions, and saves/frees memory on exit. |
| `showMenu()` | Displays the color-coded TicketChain CLI menu grouped into Setup & Passes, Transactions & Mining, and Ledger, Security & File. |
| `readSafeText()` | Reads multi-word strings using `getline(cin >> ws, text)` and replaces spaces with `'_'` so names and event titles serialize cleanly in space-delimited persistence files. |
| `clearConsole()` | Clears the terminal screen (`system("cls")` on Windows, ANSI `\033[2J\033[H` on POSIX) so each action and refreshed menu opens on a clean screen. |
| `pauseConsole()` | Waits for user input (`system("pause > nul")` on Windows, `getline` on POSIX) after an action finishes so output can be read before returning to the menu. |

### 2. Cryptography, Genesis, Merkle Root & Verifier (`[ABDULLAH]`)
| Function | Description & Working |
| :--- | :--- |
| `calculateHash(string data)` | Implements a **64-bit ARX (Add-Rotate-XOR)** hash seeded with the team's CMS IDs. Processes every byte with additions, bit rotations, and XORs, followed by 3 finalization avalanche rounds, returning a 16-character lowercase hexadecimal digest. |
| `buildTxPayload(const Transaction& tx)` | Canonicalizes transaction fields (`transactionID`, `type`, `sender`, `receiver`, `eventID`, `ticketID`, integer-cent `amount`/`fee`, `timestamp`) into a pipe-delimited string for consistent signing and Merkle hashing. |
| `signTransaction(const Transaction& tx, uint64_t privKey)` | Derives the public key binding from `privKey` and `teamSeed`, then hashes `buildTxPayload(tx) + "|" + derivedPubKey` using `calculateHash`. |
| `verifySignature(const Transaction& tx)` | Validates `COINBASE` rewards directly; for normal transactions, looks up the sender's stored `publicKey` and checks whether `tx.signature` matches the recomputed hash. |
| `calculateMerkleRoot(Transaction txs[], int count)` | Hashes each transaction (payload + signature) into leaf nodes, duplicates the last node when a level has an odd count, and hashes pairs upward until a single 16-character Merkle root remains. |
| `initGenesisBlock()` | Initializes `chain` (`difficulty = 3`, `miningReward = 50.0`), creates Block `#0` with a `TX-GENESIS-0` transaction, computes its Merkle root, mines its Proof-of-Work nonce, and sets `genesis` and `latest`. |
| `verifyBlockchain()` | Traverses the linked list from `genesis` to `latest`, checking block numbering, `previousHash == prev->currentHash`, recomputed `merkleRoot`, recomputed `currentHash`, and leading-zero PoW difficulty. Reports `[VALID]` or `[INVALID]` per block. |
| `avalancheDemo()` | Prompts for sample text, flips 1 bit (`modified[0] ^= 0x01`), hashes both strings with `calculateHash`, and counts how many of the 64 output bits differ (demonstrating ~50% avalanche diffusion). |
| `freeBlockchain()` | Walks the `Block` linked list and `delete`s every node, resetting `genesis`, `latest`, and `blockCount`. |

### 3. Smart Rules, Wallets, Events, QR Passes & Consensus (`[ABEERA]`)
| Function | Description & Working |
| :--- | :--- |
| `findWallet(string walletID)` | Linearly searches `wallets[]` by `walletID` and returns its index, or `-1` if not found. |
| `findEvent(int eventID)` | Linearly searches `events[]` by `eventID` and returns its index, or `-1` if not found. |
| `findTicket(int ticketID)` | Linearly searches `tickets[]` by `ticketID` and returns its index, or `-1` if not found. |
| `createWallet()` | Creates a Student or approved PoA Event Organizer wallet, validates non-negative starting balance, and generates deterministic `privateKey` and `publicKey` values seeded by the team CMS IDs. |
| `createEvent()` | Verifies the caller is an approved `isPoAOrganizer` wallet, then registers a new `Event` with a positive ticket price and seat supply. |
| `generateTicketQR()` | Looks up a ticket by ID and renders an 8×8 ASCII QR pass derived from its `qrPassSeal`, alongside owner, event ID, and `VALID`/`USED` status. |
| `createTransaction()` | Builds a `MINT`, `RESALE`, or `CHECKIN` transaction, signs it with the sender's private key, runs `validateTransaction()`, and adds valid transactions to `mempool` (or increments `totalTxRejected`). |
| `validateTransaction(Transaction& tx)` | Enforces smart rules before mempool entry: verifies sender, non-negative amounts, and signature; requires PoA organizer & available supply for `MINT`; enforces ownership, `VALID` state, and **1.20× face-value anti-scalping cap** for `RESALE`; and blocks **double-entry** if `state == "USED"` for `CHECKIN`. |
| `displayMempool()` | Lists all pending transactions currently waiting in `mempool[]` with type, sender, receiver, ticket ID, and miner fee. |
| `mineBlock()` | Sorts `mempool[]` by highest fee first, awards a `COINBASE` block reward (`50.0` PKR) + collected fees to the miner, executes `MINT`/`RESALE`/`CHECKIN` balance and ticket state updates, computes the Merkle root, solves the PoW nonce loop (`targetZeros` of length `difficulty`), and appends the new `Block` to the linked list. |

### 4. Explorer, Tamper Demo, Analytics & Persistence (`[HOORIA]`)
| Function | Description & Working |
| :--- | :--- |
| `displayWalletsAndTickets()` | Prints all registered wallets (with roles, balances, and public keys), live events (with minted/total seats), and issued tickets (with state and QR seal). |
| `displayBlockchain()` | Walks the entire `Block` linked list and prints each block's header metadata (`blockNumber`, `timestamp`, `nonce`, `difficulty`, `previousHash`, `merkleRoot`, `currentHash`) and all contained transactions. |
| `tamperDemo()` | Demonstrates ledger immutability by temporarily altering a transaction's `receiver` and `amount` inside a block, running `verifyBlockchain()` to trigger Merkle/hash mismatch alerts, and restoring the original values afterward so the live session stays intact. |
| `displaySummaryReport()` | Displays session statistics: total blocks, blocks mined, confirmed/rejected transactions, pending mempool count, wallets/events/tickets count, total fees collected, PoW hash attempts, total mining time, and average hashrate (H/s). |
| `saveBlockchain()` | Writes session statistics, wallets, events, tickets, mempool transactions, and every block (with its transactions) to `ticketchain_data.txt`. |
| `loadBlockchain()` | Reads `ticketchain_data.txt` at startup (if present), frees the temporary genesis block, and reconstructs all arrays, counters, and the `Block` linked list. |
