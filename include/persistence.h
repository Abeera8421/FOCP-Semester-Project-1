#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>

// Returns the active ledger file path (TICKETCHAIN_DATA_FILE env var or "ticketchain_data.txt")
std::string getDataFilePath();

// File-Based Persistence
bool saveData();
bool loadData();

// Legacy CLI wrappers
void saveBlockchain();
void loadBlockchain();

#endif // PERSISTENCE_H
