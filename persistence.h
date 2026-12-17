#ifndef PERSISTENCE_H
#define PERSISTENCE_H

#include <string>

extern const std::string DATA_FILE;

// File-Based Persistence
void saveBlockchain();
void loadBlockchain();

#endif // PERSISTENCE_H
