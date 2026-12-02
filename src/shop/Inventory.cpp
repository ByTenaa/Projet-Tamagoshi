#include "shop/Inventory.hpp"

const std::string& Equipped::get(AccessorySlot slot) const {
    switch (slot) {
        case AccessorySlot::Head: return head;
        case AccessorySlot::Face: return face;
        default: return neck;
    }
}

void Equipped::set(AccessorySlot slot, const std::string& id) {
    switch (slot) {
        case AccessorySlot::Head: head = id; break;
        case AccessorySlot::Face: face = id; break;
        default: neck = id; break;
    }
}

Inventory::Inventory() { reset(); }

void Inventory::reset() {
    owned.clear();
    owned.insert(Catalog::defaultTheme());
    equipped = Equipped{};
    theme = Catalog::defaultTheme();
}

bool Inventory::equip(const std::string& id) {
    const ShopItem* item = Catalog::find(id);
    if (!item || item->category != ItemCategory::Accessory || !owns(id)) return false;
    equipped.set(item->slot, id);
    return true;
}

void Inventory::unequip(AccessorySlot slot) { equipped.set(slot, ""); }

bool Inventory::isEquipped(const std::string& id) const {
    return !id.empty() && (equipped.head == id || equipped.face == id || equipped.neck == id);
}

bool Inventory::selectTheme(const std::string& id) {
    const ShopItem* item = Catalog::find(id);
    if (!item || item->category != ItemCategory::Theme || !owns(id)) return false;
    theme = id;
    return true;
}

void Inventory::restore(const std::set<std::string>& ownedIds, const Equipped& worn, const std::string& themeId) {
    reset();
    for (const auto& id : ownedIds) {
        const ShopItem* item = Catalog::find(id);
        if (item && item->category != ItemCategory::Boost) owned.insert(id);   // les boosts ne se possèdent pas
    }
    for (AccessorySlot slot : {AccessorySlot::Head, AccessorySlot::Face, AccessorySlot::Neck}) {
        const std::string& id = worn.get(slot);
        const ShopItem* item = Catalog::find(id);
        if (item && item->category == ItemCategory::Accessory && item->slot == slot) equip(id);
    }
    selectTheme(themeId);
}
