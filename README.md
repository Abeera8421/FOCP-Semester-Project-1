# ENTRYX (TicketChain) — Blockchain Event Ticketing System

**Course:** CS 110: Fundamentals of Computer Programming (Semester Project — Phase II)  
**Institution:** National University of Sciences & Technology (NUST), SEECS — Faculty of Computing (BESE-26 / BESE-17 A)  
**Instructor:** Dr. Momina Moetesum  
**Repository:** [https://github.com](https://github.com/Abeera8421/FOCP-Semester-Project-1.git](https://github.com/Abeera8421/FOCP-Semester-Project-1.git)

---

## Overview

**ENTRYX (TicketChain)** is a procedural C++ console and web-capable blockchain application designed to secure campus event tickets against counterfeiting, scalping, and duplicate gate entries. Built strictly without OOP classes, it combines a singly-linked Proof-of-Work (PoW) ledger, a custom 64-bit ARX hash function seeded with team CMS IDs, cent-accurate digital signatures, pairwise Merkle root verification, Proof-of-Authority (PoA) event creation, smart resale/gate rules, manual & automatic tamper/restore tools, and `<fstream>` disk persistence.

### Team Members (CMS IDs used for deterministic seeding)

* **Abdullah Anwar (`588618`)** — Custom 64-bit ARX hash engine, 1-bit Avalanche demo, cent-accurate digital signatures, pairwise Merkle root, Genesis Block #0 anchor, heap cleanup, modular refactoring, and full-stack C++ REST API (`server.cpp`) + React web frontend (`frontend/`)
* **Abeera Ahsan (`586533`)** — PoA wallets & events, smart-rule validation (`MINT`, `1.2x` anti-scalping resale cap, one-time venue gate check-in), priority Mempool, Proof-of-Work mining, dynamic 8×8 ASCII QR passes, ENTRYX ASCII banner & ANSI color UI, manual tamper/restore suite (Options 13–14), verification check `(f)`, live file reload (Option 15), space sanitization, and Phase-II documentation
* **Hooria Mansoor (`589529`)** — Base Blockchain Explorer (Option 8), initial verifier checks `(a)`–`(e)`, auto tamper demo (Option 10), base `<fstream>` save/load persistence, and base summary metrics

---

## Build & Run

### 1. macOS / Linux (Terminal)
Compile all C++ source files using `g++` (C++17):

    g++ -Wall -Wextra -std=c++17 -pthread -Iinclude -Ivendor src/*.cpp -o ticketchain

Run the application in terminal CLI mode:

    ./ticketchain

*(To start with a fresh ledger, remove any existing save file first: `rm -f ticketchain_data.txt && ./ticketchain`.)*

### 2. Windows (Command Prompt / PowerShell)
Compile with `g++` (MinGW/MSYS2):

    g++ -Wall -Wextra -std=c++17 -Iinclude -Ivendor src/main.cpp src/state.cpp src/ui.cpp src/crypto.cpp src/tickets.cpp src/transactions.cpp src/blockchain.cpp src/persistence.cpp src/server.cpp -lws2_32 -o ticketchain.exe

Run the application:

    .\ticketchain.exe

### 3. Optional Web Server Mode
Launch the built-in C++ HTTP REST server on port `8080`:

    ./ticketchain --server 8080

---

## Repository Structure

    FOCP-Semester-Project-1/
    ├── include/                  # Header files (.h)
    │   ├── types.h               # Shared constants, ANSI colors, 6 core structs & extern globals
    │   ├── state.h               # Global array & session counter declarations
    │   ├── ui.h                  # ENTRYX CLI menu & console/input helper declarations
    │   ├── crypto.h              # 64-bit ARX hash, signing, Merkle root & avalanche demo
    │   ├── tickets.h             # Wallets, PoA events, QR passes & lookup helpers
    │   ├── transactions.h        # Transaction creation, smart rules, mempool & PoW mining
    │   ├── blockchain.h          # Genesis, verification (a)-(f), explorer, tamper/restore & summary report
    │   ├── persistence.h         # File-based state & blockchain save/load
    │   └── server.h              # Optional HTTP REST API interface
    ├── src/                      # Source files (.cpp)
    │   ├── main.cpp              # Application entry point, CLI menu loop & --server flag
    │   ├── state.cpp             # Global state & session statistics definitions
    │   ├── ui.cpp                # ENTRYX ASCII banner, ANSI menu & cross-platform console helpers
    │   ├── crypto.cpp            # 64-bit ARX hash, signing, Merkle root & avalanche demo
    │   ├── tickets.cpp           # Wallets, PoA events, QR passes & display helpers
    │   ├── transactions.cpp      # Transaction creation, smart rules, mempool & PoW mining
    │   ├── blockchain.cpp        # Genesis, verification (a)-(f), explorer, tamper/restore & summary report
    │   ├── persistence.cpp       # File-based state & blockchain save/load (<fstream>)
    │   └── server.cpp            # C++ HTTP server endpoints for web frontend
    ├── vendor/                   # Single-header HTTP & JSON libraries
    ├── frontend/                 # React web dashboard
    ├── .vscode/                  # VS Code build & IntelliSense configuration
    ├── ticketchain_data.txt      # Auto-generated persistence file (created on save/exit)
    ├── README.md                 # Project documentation & user manual
    └── LICENSE                   # Repository license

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

## Transaction Lifecycle

    [1. INITIATION: MINT / RESALE / CHECKIN]
                      |
                      v
    [2. DIGITAL SIGNATURE: signTransaction() with sender privateKey]
                      |
                      v
    [3. SMART-RULE GATEKEEPER: validateTransactionCore()]
        |-- Fails (Scalping > 1.2x / Unauthorized / Double-Entry) --> [REJECTED]
        |-- Passes --> [4. MEMPOOL QUEUE: Status = "PENDING"]
                                      |
                                      v
    [5. PRIORITY SORT & EXECUTION: mineBlockCore()]
        - Sort mempool by HIGHEST miner fee first
        - Allocate new Block() on heap & add 50 PKR COINBASE reward
        - Transfer PKR, update ticket owner/state, regenerate 16-char ARX QR seal
                                      |
                                      v
    [6. MERKLE ROOT & POW: Loop nonce until hash starts with "000" -> Link Block* next]

---

## Function Reference & How Each Works

### 1. Menu & Console Helpers (`[ABEERA]`)

| Function | Description & Working |
| :--- | :--- |
| `main()` | Initializes the Genesis block, loads saved state from `ticketchain_data.txt` if present, supports `--server` mode, runs the interactive menu loop (Options `0`–`15`), clears/pauses the console between actions, and saves/frees memory on exit. |
| `showMenu()` | Displays the **ENTRYX** block-letter ASCII art banner and ANSI color-coded CLI menu grouped into Setup & Passes, Transactions & Mining, and Ledger Auditing, Tamper & Persistence. |
| `readSafeText()` | Reads multi-word strings using `getline(cin >> ws, text)` and replaces spaces with `'_'` so names and event titles serialize cleanly in space-delimited persistence files. |
| `clearConsole()` | Clears the terminal screen (`system("cls")` on Windows, ANSI `\033[2J\033[H` on macOS/POSIX) so each action and refreshed menu opens on a clean screen. |
| `pauseConsole()` | Flushes trailing input buffer characters and waits for user confirmation (`system("pause > nul")` on Windows, `getline` on macOS/POSIX) before returning to the menu. |

### 2. Cryptography, Genesis & Merkle Root (`[ABDULLAH]`)

| Function | Description & Working |
| :--- | :--- |
| `calculateHash(string data)` | Implements a **64-bit ARX (Add-Rotate-XOR)** hash seeded with the team's CMS IDs. Processes every byte with additions, bit rotations, and XORs, followed by 3 finalization avalanche rounds, returning a 16-character lowercase hexadecimal digest. |
| `buildTxPayload(const Transaction& tx)` | Canonicalizes transaction fields (`transactionID`, `type`, `sender`, `receiver`, `eventID`, `ticketID`, integer-cent `amount` / `fee`, `timestamp`) into a pipe-delimited string for consistent signing and Merkle hashing. |
| `signTransaction(const Transaction& tx, uint64_t privKey)` | Derives the public key binding from `privKey` and `teamSeed`, then hashes `buildTxPayload(tx) + "\|" + derivedPubKey`. |
| `verifySignature(const Transaction& tx)` | Validates `COINBASE` rewards directly; for normal transactions, looks up the sender's stored `publicKey` and checks whether `tx.signature` matches the recomputed hash. |
| `calculateMerkleRoot(Transaction txs[], int count)` | Hashes each transaction (`payload + signature`) into leaf nodes, duplicates the last node when a level has an odd count, and hashes pairs upward until a single 16-character Merkle root remains. |
| `initGenesisBlock()` | Initializes `chain` (`difficulty = 3`, `miningReward = 50.0`), creates Block `#0` containing team name, member names, and message, computes its Merkle root, mines its Proof-of-Work nonce, and sets `genesis` and `latest`. |
| `avalancheDemo()` | Prompts for sample text, flips 1 bit (`modified[0] ^= 0x01`), hashes both strings with `calculateHash`, and counts how many of the 64 output bits differ (demonstrating ~50% avalanche diffusion). |
| `freeBlockchain()` | Walks the `Block` linked list and `delete`s every node, resetting `genesis`, `latest`, and `blockCount`. |

### 3. Smart Rules, Wallets, Events, QR Passes & Consensus (`[ABEERA]`)

| Function | Description & Working |
| :--- | :--- |
| `findWallet(string walletID)` | Linearly searches `wallets[]` by `walletID` and returns its index, or `-1` if not found. |
| `findEvent(int eventID)` | Linearly searches `events[]` by `eventID` and returns its index, or `-1` if not found. |
| `findTicket(int ticketID)` | Linearly searches `tickets[]` by `ticketID` and returns its index, or `-1` if not found. |
| `createWallet()` / `createWalletCore()` | Sanitizes inputs, creates a Student or approved PoA Event Organizer wallet, validates non-negative starting balance, and generates deterministic `privateKey` and `publicKey` values seeded by the team CMS IDs. |
| `createEvent()` / `createEventCore()` | Verifies the caller is an approved `isPoAOrganizer` wallet, sanitizes event names, and registers a new `Event` with a positive ticket price and seat supply. |
| `generateTicketQR()` / `renderTicketQR()` | Looks up a ticket by ID and renders an 8×8 ASCII QR pass derived from its `qrPassSeal`, alongside owner, event ID, and `VALID` / `USED` status. |
| `createTransaction()` / `createTransactionCore()` | Builds a `MINT`, `RESALE`, or `CHECKIN` transaction, signs it with the sender's private key, runs `validateTransactionCore()`, and adds valid transactions to `mempool` (or increments `totalTxRejected`). |
| `validateTransactionCore()` | Enforces smart rules before mempool entry: verifies sender, non-negative amounts, and signature; requires PoA organizer & available supply for `MINT`; enforces ownership, `VALID` state, and **`1.20x` face-value anti-scalping cap** for `RESALE`; and blocks double-entry if `state == "USED"` for `CHECKIN`. |
| `displayMempool()` | Lists all pending transactions currently waiting in `mempool[]` with type, sender, receiver, ticket ID, and miner fee. |
| `mineBlock()` / `mineBlockCore()` | Sorts `mempool[]` by highest fee first, awards a `COINBASE` block reward (`50.0` PKR) + collected fees to the miner, re-validates and executes `MINT` / `RESALE` / `CHECKIN` balance and ticket state updates, regenerates `qrPassSeal` on resale, computes the Merkle root, solves the PoW nonce loop (`targetZeros` of length `difficulty`), and appends the new `Block` to the linked list. |
| `displayWalletsAndTickets()` | Prints all registered wallets (with roles, balances, and public keys), live events (with minted/total seats), and issued tickets (with state and QR seal). |

### 4. Explorer, Verifier, Tamper/Restore Suite, Analytics & Persistence (`[HOORIA & ABEERA]`)

| Function | Description & Working |
| :--- | :--- |
| `displayBlockchain()` | Walks the entire `Block` linked list and prints each block's header metadata (`blockNumber`, `timestamp`, `nonce`, `difficulty`, `previousHash`, `merkleRoot`, `currentHash`) and all contained transactions. |
| `verifyBlockchain()` / `verifyBlockchainCore()` | Traverses the linked list from `genesis` to `latest`, auditing checks `(a)`–`(f)`: block numbering, `previousHash == prev->currentHash`, recomputed `merkleRoot`, recomputed `currentHash`, leading-zero PoW difficulty, transaction signatures, non-negative balances, and no double-spends. Reports `[VALID]` or `[INVALID]` with exact reasons per block. |
| `tamperDemo()` | Option `10`: Runs an automated tamper demonstration by temporarily altering a transaction's `receiver` and `amount`, running `verifyBlockchain()` to trigger mismatch alerts, and restoring the original values afterward. |
| `manualTamperBlock()` | Option `13` (`[ABEERA]`): Lets the user select any block and transaction index to manually modify `receiver` and `amount` in memory so `verifyBlockchain()` catches the live tamper. |
| `restoreTamperedBlock()` | Option `14` (`[ABEERA]`): Restores the backed-up transaction fields modified by Option `13` so the chain returns to `100% VALID`. |
| `displaySummaryReport()` | Displays session statistics: total blocks, blocks mined, confirmed/rejected transactions, pending mempool count, registered wallets, **richest wallet**, live events/tickets count, total fees collected, PoW hash attempts, total mining time, **average mining time**, and average hashrate (`H/s`). |
| `saveBlockchain()` / `saveData()` | Option `12`: Writes session statistics, wallets, events, tickets, mempool transactions, and every block (with its transactions) to `ticketchain_data.txt`. |
| `loadBlockchain()` / `loadData()` | Startup & Option `15` (`[ABEERA]`): Reads `ticketchain_data.txt`, frees the existing linked list, and reconstructs all arrays, counters, and the `Block` linked list (allowing live reload of hand-edited save files during verification tests). |

---

## Interactive Menu Guide & Sample Walkthrough

1. **Setup (`Options 1 & 3`):** Create PoA Organizer `ORG1` (`5000 PKR`, Organizer = `1`) and Students `ALI` (`3000 PKR`, Organizer = `0`) and `SARA` (`3000 PKR`, Organizer = `0`). Create Event `#1` (`NUST_Olympiad`, `1000 PKR`, `50` seats) using `ORG1`.
2. **Mint & Mine (`Options 4, 5, 6, 7`):** Queue a `MINT` for `ALI` (`10 PKR` fee) and `SARA` (`50 PKR` fee). Run `Option 6` with miner `ORG1`—Sara's higher-fee transaction packs first, Block `#1` mines with a `"000..."` hash, and `Option 7` renders the 8×8 ASCII QR pass.
3. **Anti-Scalping & Resale (`Options 4, 6, 7`):** Attempting to resell Ali's `1000 PKR` ticket for `1500 PKR` is rejected (`> 1200 PKR` `1.2x` cap). Reselling for `1150 PKR` succeeds, transfers ownership to `SARA`, and regenerates the QR security seal.
4. **Gate Check-In & Verification (`Options 4, 6, 9, 13, 14, 15, 0`):** Scan Sara's ticket at `VENUE_GATE` and mine Block `#3` (status flips to `USED`, blocking duplicate scans). Run `Option 9` to verify `100% VALID`, test tamper detection via `Option 13` / `14` or file reload via `Option 12` / `15`, and exit with `Option 0` to view the session summary report.

---

## Team Contribution Matrix

| Feature / Deliverable | Abdullah Anwar (`588618`) | Abeera Ahsan (`586533`) | Hooria Mansoor (`589529`) |
| :--- | :---: | :---: | :---: |
| **Core Structs & Global State (`types.h`, `state.h/.cpp`)** | **Lead** | Co-Design | — |
| **Custom 64-Bit ARX Hash & 1-Bit Avalanche Demo (`crypto.cpp`)** | **Lead** | — | — |
| **Cent-Accurate Digital Signatures & Pairwise Merkle Root (`crypto.cpp`)** | **Lead** | Integration | — |
| **Genesis Block #0 Anchor, Identity Payload & Heap Cleanup (`blockchain.cpp`)** | **Lead** | Identity Payload | — |
| **PoA Wallets, Events & Dynamic 8×8 ASCII QR Pass (`tickets.cpp`)** | — | **Lead** | — |
| **Smart Rules: `1.2x` Anti-Scalping & Gate Check-In (`transactions.cpp`)** | — | **Lead** | — |
| **Priority Mempool, Intra-Block Guard & PoW Mining (`transactions.cpp`)** | Hashing Hook | **Lead** | — |
| **ENTRYX ASCII Art Banner, ANSI Colors & Input Guards (`ui.cpp`, `main.cpp`)** | Architecture | **Lead** | — |
| **Modular `.h`/`.cpp` Refactoring, REST API & React Frontend (`server.cpp`, `frontend/`)** | **Lead** | Testing | — |
| **Integrity Verifier `(a)`–`(e)` & Check `(f)` Double-Spend/Balance Audit (`blockchain.cpp`)** | Signature Check | **Check `(f)` Lead** | **Checks `(a)`–`(e)`** |
| **Blockchain Explorer & Auto Tamper Demo (`blockchain.cpp`)** | — | — | **Lead** |
| **Manual Tamper & Restore Suite — Options 13 & 14 (`blockchain.cpp`)** | — | **Lead** | — |
| **Disk Persistence `<fstream>`, Space Sanitization & Live Reload — Option 15 (`persistence.cpp`, `tickets.cpp`)** | — | **Sanitization & Reload** | **Base Save/Load** |
| **Session Summary Report — Richest Wallet & Average Mining Time (`blockchain.cpp`)** | — | **Extended Metrics** | **Base Metrics** |
| **GitHub Integration, Presentation Slides, README & Phase-II Technical Report** | **Co-Author** | **Co-Author** | — |

---

## Conclusion

**ENTRYX** demonstrates how core procedural C++ constructs—plain structures, fixed-capacity arrays, dynamic heap memory, and singly-linked lists—can be combined to build a verifiable, tamper-evident event ticketing system from scratch. By uniting a custom CMS-seeded 64-bit ARX hash function, digital signatures, pairwise Merkle trees, Proof-of-Work mining, and domain-specific smart rules (Proof-of-Authority event issuance, a 1.2x anti-scalping resale cap, and one-time venue gate entry), the system prevents counterfeit tickets, unauthorized resales, and duplicate gate scans while maintaining full disk persistence and real-time integrity auditing.

---

## AI Usage Statement

Generative AI tools were used strictly as a supplementary engineering and documentation assistant during the development of **ENTRYX**. Specifically, AI assistance was utilized to help debug terminal input-buffer handling on macOS, refine space-sanitization and intra-block validation edge cases, structure the ASCII transaction lifecycle diagram, and format the technical report and presentation slides. All core procedural architecture, custom 64-bit ARX hashing logic, smart-rule validation algorithms, Proof-of-Work mining routines, ledger verification checks, and live system testing were designed, implemented, and verified by the team members.
