// Les règles d'achat. Aucune interface ici : on donne à Shop les objets du jeu (porte-monnaie,
// inventaire, créature, boosts) et il applique les règles. (L'écran de la boutique est dans ui/ShopScreen.)
#pragma once

#include <string>

#include "economy/Wallet.hpp"
#include "model/Creature.hpp"
#include "shop/ActiveBoosts.hpp"
#include "shop/Inventory.hpp"

enum class PurchaseResult {
    Ok,
    UnknownItem,
    AlreadyOwned,      // accessoire ou thème déjà acheté
    NotEnoughCoins,
    NotNeeded          // boost inutile : la jauge visée est déjà (presque) pleine
};

std::string toMessage(PurchaseResult result, const std::string& itemName);

class Shop {
public:
    // Achète l'objet. Accessoire : acheté et porté tout de suite. Thème : acheté et appliqué.
    // Boost : consommé tout de suite (jauge qui remonte, ou minuteur qui démarre).
    // Si le résultat n'est pas Ok, rien n'a changé (aucune pièce débitée).
    static PurchaseResult buy(const std::string& id, Wallet& wallet, Inventory& inventory, Creature& creature,
                              ActiveBoosts& boosts);

    // Objet déjà possédé : accessoire -> le porter / l'enlever ; thème -> l'appliquer. Renvoie true si ça a changé.
    static bool toggle(const std::string& id, Inventory& inventory);
};
