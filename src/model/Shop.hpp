// Shop : le catalogue (boosts et décors), les décors possédés, le décor affiché, et l'achat.
#pragma once

#include <string>
#include <vector>

#include "model/Creature.hpp"

struct ShopItem {
    std::string id;        // « feast », « night »... (aussi le nom de l'image du décor)
    std::string name;      // nom affiché, en français
    int price = 0;
    bool isDecor = false;
    NeedKind need = NeedKind::Hunger;   // boost : la jauge visée...
    float gain = 0.f;                   // ... et ce qu'il ajoute
};

enum class PurchaseResult {
    Bought,          // payé et appliqué
    DecorApplied,    // décor déjà possédé : on le met, sans payer
    Useless,         // boost pour une jauge déjà >= 95 : rien n'est débité
    NotEnoughCoins,
    Unknown          // identifiant inconnu
};

class Shop {
public:
    Shop();

    PurchaseResult buy(const std::string& itemId, int& coins, Creature& creature);
    const std::vector<ShopItem>& getItems() const { return items; }
    const ShopItem* find(const std::string& itemId) const;
    bool owns(const std::string& decorId) const;
    const std::string& getDecor() const { return decor; }
    const std::vector<std::string>& getOwnedDecors() const { return ownedDecors; }

    void restore(const std::vector<std::string>& owned, const std::string& currentDecor);   // chargement
    void reset();   // seulement la ferme, gratuite

private:
    std::vector<ShopItem> items;
    std::vector<std::string> ownedDecors;
    std::string decor;
};
