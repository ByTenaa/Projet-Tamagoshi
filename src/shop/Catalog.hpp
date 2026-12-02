// Le catalogue de la boutique : tout ce qu'on peut acheter.
//   - les ACCESSOIRES se portent sur la tête, le visage ou le cou (un objet par emplacement) ;
//   - les BOOSTS s'utilisent tout de suite (jauge qui remonte, ou effet temporaire) ;
//   - les THÈMES changent le décor (la prairie est offerte).
#pragma once

#include <string>
#include <vector>

enum class ItemCategory { Accessory, Boost, Theme };
enum class AccessorySlot { Head, Face, Neck };
enum class BoostEffect { Feast, Bath, Party, SlowDecay, Lucky };

struct ShopItem {
    std::string id;            // identifiant stable (sert aux fichiers d'images et à la sauvegarde)
    std::string name;
    std::string description;
    ItemCategory category;
    int price;
    AccessorySlot slot = AccessorySlot::Head;   // seulement pour les accessoires
    BoostEffect effect = BoostEffect::Feast;    // seulement pour les boosts
};

class Catalog {
public:
    static const std::vector<ShopItem>& all();
    static const ShopItem* find(const std::string& id);          // nullptr si inconnu
    static std::vector<const ShopItem*> byCategory(ItemCategory category);
    static const std::string& defaultTheme();                    // "meadow" (offert)
};

std::string toString(AccessorySlot slot);
