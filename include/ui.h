#ifndef UI_H
#define UI_H

#include <string>

// Menu & Console Helpers
void showMenu();
std::string readSafeText();
void clearConsole();
void pauseConsole();

// Interactive CLI wrappers (handle std::cin prompts)
void createWallet();
void createEvent();
void generateTicketQR();
void createTransaction();
void mineBlock();

#endif // UI_H
