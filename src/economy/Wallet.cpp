#include "economy/Wallet.hpp"

void Wallet::add(int amount) {
    if (amount > 0) coins += amount;
}

bool Wallet::spend(int amount) {
    if (amount < 0 || amount > coins) return false;
    coins -= amount;
    return true;
}
