# ENTRYX (TicketChain) — Blockchain Event Ticketing System

**Course:** CS 110: Fundamentals of Computer Programming (Semester Project — Phase II)  
**Institution:** National University of Sciences & Technology (NUST), SEECS — Faculty of Computing (BESE-26 / BESE-17 A)  
**Instructor:** Dr. Momina Moetesum  
**Repository:** https://github.com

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
