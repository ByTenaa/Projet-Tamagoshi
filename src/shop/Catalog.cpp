#include "shop/Catalog.hpp"

#include <string>

#include "Config.hpp"

namespace {

std::vector<ShopItem> build() {
    std::vector<ShopItem> v;
    auto accessory = [&](const char* id, const char* name, const char* desc, int price, AccessorySlot slot) {
        ShopItem it{id, name, desc, ItemCategory::Accessory, price};
        it.slot = slot;
        v.push_back(it);
    };
    auto boost = [&](const char* id, const char* name, const std::string& desc, int price, BoostEffect effect) {
        ShopItem it{id, name, desc, ItemCategory::Boost, price};
        it.effect = effect;
        v.push_back(it);
    };
    auto theme = [&](const char* id, const char* name, const char* desc, int price) {
        v.push_back(ShopItem{id, name, desc, ItemCategory::Theme, price});
    };

    // Accessoires
    accessory("party_hat", "Chapeau de fête", "Un chapeau pointu et rayé pour faire la fête.", 30, AccessorySlot::Head);
    accessory("cap", "Casquette", "Une casquette rouge très sportive.", 45, AccessorySlot::Head);
    accessory("wizard_hat", "Chapeau de sorcier", "Pointu, violet et rempli d'étoiles.", 90, AccessorySlot::Head);
    accessory("crown", "Couronne", "Pour une patate qui se sent reine.", 150, AccessorySlot::Head);
    accessory("round_glasses", "Lunettes rondes", "L'air savant garanti.", 40, AccessorySlot::Face);
    accessory("sunglasses", "Lunettes de soleil", "Cool, même la nuit.", 70, AccessorySlot::Face);
    accessory("bowtie", "Nœud papillon", "Très chic pour les grandes occasions.", 35, AccessorySlot::Neck);
    accessory("scarf", "Écharpe", "Rayée, douce et bien chaude.", 55, AccessorySlot::Neck);

    // Boosts (utilisés immédiatement)
    boost("feast", "Festin royal", "Faim +" + std::to_string(static_cast<int>(cfg::FeastHungerGain)) + " tout de suite.", 40,
          BoostEffect::Feast);
    boost("bath", "Bain moussant", "Propreté +" + std::to_string(static_cast<int>(cfg::BathCleanlinessGain)) + " tout de suite.",
          35, BoostEffect::Bath);
    boost("party", "Grande fête", "Bonheur +" + std::to_string(static_cast<int>(cfg::PartyHappinessGain)) + " tout de suite.", 45,
          BoostEffect::Party);
    boost("slow", "Potion de lenteur", "Les jauges baissent 2 fois moins vite pendant 3 minutes.", 90, BoostEffect::SlowDecay);
    boost("lucky", "Trèfle porte-bonheur", "Les pièces gagnées sont doublées pendant 3 minutes.", 70, BoostEffect::Lucky);

    // Thèmes de fond
    theme("meadow", "Ferme", "La ferme de départ, offerte.", 0);
    theme("night", "Nuit étoilée", "Lune, étoiles et lucioles.", 80);
    theme("beach", "Plage", "Sable chaud, vagues et parasol.", 100);
    theme("snow", "Neige", "Sapins, montagnes et bonhomme de neige.", 100);
    theme("candy", "Pays des bonbons", "Sucettes, arc-en-ciel et chocolat.", 120);
    theme("space", "Espace", "Planètes, comètes et sol lunaire.", 150);
    return v;
}

}  // namespace

const std::vector<ShopItem>& Catalog::all() {
    static const std::vector<ShopItem> items = build();
    return items;
}

const ShopItem* Catalog::find(const std::string& id) {
    for (const auto& it : all()) {
        if (it.id == id) return &it;
    }
    return nullptr;
}

std::vector<const ShopItem*> Catalog::byCategory(ItemCategory category) {
    std::vector<const ShopItem*> out;
    for (const auto& it : all()) {
        if (it.category == category) out.push_back(&it);
    }
    return out;
}

const std::string& Catalog::defaultTheme() {
    static const std::string theme = "meadow";
    return theme;
}

std::string toString(AccessorySlot slot) {
    switch (slot) {
        case AccessorySlot::Head: return "tête";
        case AccessorySlot::Face: return "visage";
        case AccessorySlot::Neck: return "cou";
    }
    return "?";
}
