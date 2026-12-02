#include "shop/Shop.hpp"

#include "Config.hpp"

namespace {

// La jauge visée par un boost instantané est-elle déjà pleine ? (alors l'acheter serait du gâchis)
bool isUseless(const ShopItem& item, const Creature& creature) {
    switch (item.effect) {
        case BoostEffect::Feast: return creature.getHunger().getValue() >= cfg::BoostUselessAbove;
        case BoostEffect::Bath: return creature.getCleanliness().getValue() >= cfg::BoostUselessAbove;
        case BoostEffect::Party: return creature.getHappiness().getValue() >= cfg::BoostUselessAbove;
        default: return false;   // les boosts temporaires se cumulent toujours
    }
}

void applyBoost(const ShopItem& item, Creature& creature, ActiveBoosts& boosts) {
    switch (item.effect) {
        case BoostEffect::Feast: creature.getHunger().increase(cfg::FeastHungerGain); break;
        case BoostEffect::Bath: creature.getCleanliness().increase(cfg::BathCleanlinessGain); break;
        case BoostEffect::Party: creature.getHappiness().increase(cfg::PartyHappinessGain); break;
        case BoostEffect::SlowDecay:
        case BoostEffect::Lucky: boosts.activate(item.effect); break;
    }
    creature.update(0.f);   // recalcule les états tout de suite (sans faire passer le temps)
}

}  // namespace

std::string toMessage(PurchaseResult result, const std::string& itemName) {
    switch (result) {
        case PurchaseResult::Ok: return itemName + " : acheté !";
        case PurchaseResult::UnknownItem: return "Objet inconnu.";
        case PurchaseResult::AlreadyOwned: return "Tu possèdes déjà cet objet.";
        case PurchaseResult::NotEnoughCoins: return "Pas assez de pièces !";
        case PurchaseResult::NotNeeded: return "Inutile : la jauge est déjà pleine.";
    }
    return "";
}

PurchaseResult Shop::buy(const std::string& id, Wallet& wallet, Inventory& inventory, Creature& creature,
                         ActiveBoosts& boosts) {
    const ShopItem* item = Catalog::find(id);
    if (!item) return PurchaseResult::UnknownItem;

    if (item->category != ItemCategory::Boost && inventory.owns(id)) return PurchaseResult::AlreadyOwned;
    if (item->category == ItemCategory::Boost && isUseless(*item, creature)) return PurchaseResult::NotNeeded;
    if (!wallet.spend(item->price)) return PurchaseResult::NotEnoughCoins;

    switch (item->category) {
        case ItemCategory::Accessory:
            inventory.add(id);
            inventory.equip(id);
            break;
        case ItemCategory::Theme:
            inventory.add(id);
            inventory.selectTheme(id);
            break;
        case ItemCategory::Boost:
            applyBoost(*item, creature, boosts);
            break;
    }
    return PurchaseResult::Ok;
}

bool Shop::toggle(const std::string& id, Inventory& inventory) {
    const ShopItem* item = Catalog::find(id);
    if (!item || !inventory.owns(id)) return false;
    if (item->category == ItemCategory::Accessory) {
        if (inventory.isEquipped(id)) {
            inventory.unequip(item->slot);
            return true;
        }
        return inventory.equip(id);
    }
    if (item->category == ItemCategory::Theme) {
        if (inventory.getTheme() == id) return false;
        return inventory.selectTheme(id);
    }
    return false;
}
