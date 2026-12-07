#include "model/Shop.hpp"

#include <algorithm>

namespace {
const char* const FreeDecor = "meadow";

ShopItem boost(const char* id, const char* name, int price, NeedKind need) {
    return {id, name, price, false, need, cfg::BoostGain};
}

ShopItem decorItem(const char* id, const char* name, int price) {
    return {id, name, price, true, NeedKind::Hunger, 0.f};
}
}  // namespace

Shop::Shop()
    : items{boost("feast", "Festin royal", cfg::FeastPrice, NeedKind::Hunger),
            boost("bath", "Bain moussant", cfg::BathPrice, NeedKind::Cleanliness),
            boost("party", "Grande fête", cfg::PartyPrice, NeedKind::Happiness),
            decorItem(FreeDecor, "Ferme", 0),
            decorItem("night", "Nuit étoilée", cfg::NightPrice),
            decorItem("beach", "Plage", cfg::BeachPrice),
            decorItem("snow", "Neige", cfg::SnowPrice),
            decorItem("candy", "Pays des bonbons", cfg::CandyPrice),
            decorItem("space", "Espace", cfg::SpacePrice)} {
    reset();
}

PurchaseResult Shop::buy(const std::string& itemId, int& coins, Creature& creature) {
    const ShopItem* item = find(itemId);
    if (!item) return PurchaseResult::Unknown;

    if (item->isDecor) {
        if (owns(item->id)) {
            decor = item->id;
            return PurchaseResult::DecorApplied;
        }
        if (coins < item->price) return PurchaseResult::NotEnoughCoins;
        coins -= item->price;
        ownedDecors.push_back(item->id);
        decor = item->id;
        return PurchaseResult::Bought;
    }

    if (creature.getNeed(item->need) >= cfg::BoostUselessAbove) return PurchaseResult::Useless;
    if (coins < item->price) return PurchaseResult::NotEnoughCoins;
    coins -= item->price;
    creature.changeNeed(item->need, item->gain);
    return PurchaseResult::Bought;
}

const ShopItem* Shop::find(const std::string& itemId) const {
    for (const ShopItem& item : items)
        if (item.id == itemId) return &item;
    return nullptr;
}

bool Shop::owns(const std::string& decorId) const {
    return std::find(ownedDecors.begin(), ownedDecors.end(), decorId) != ownedDecors.end();
}

void Shop::restore(const std::vector<std::string>& owned, const std::string& currentDecor) {
    reset();
    // On ne garde que les décors connus : un fichier abîmé ne peut pas inventer un décor
    for (const std::string& id : owned) {
        const ShopItem* item = find(id);
        if (item && item->isDecor && !owns(id)) ownedDecors.push_back(id);
    }
    if (owns(currentDecor)) decor = currentDecor;
}

void Shop::reset() {
    ownedDecors = {FreeDecor};
    decor = FreeDecor;
}
