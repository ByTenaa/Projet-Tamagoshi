// La monnaie du jeu : les pièces. On en gagne dans les mini-jeux et à chaque évolution,
// on les dépense dans la boutique.
#pragma once

class Wallet {
public:
    explicit Wallet(int initialCoins = 0) : coins(initialCoins < 0 ? 0 : initialCoins) {}

    int getCoins() const { return coins; }
    void setCoins(int value) { coins = value < 0 ? 0 : value; }   // chargement d'une sauvegarde
    bool canAfford(int price) const { return price <= coins; }

    void add(int amount);        // gain (les montants négatifs sont ignorés)
    bool spend(int amount);      // dépense : refusée (false) si on n'a pas assez, rien n'est débité

private:
    int coins;
};
