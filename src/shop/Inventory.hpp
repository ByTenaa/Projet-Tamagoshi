// Ce que le joueur possède : accessoires, thèmes de fond, et ce qui est porté / choisi en ce moment.
#pragma once

#include <set>
#include <string>

#include "shop/Catalog.hpp"

// Les accessoires portés : un identifiant par emplacement (chaîne vide = rien).
struct Equipped {
    std::string head;
    std::string face;
    std::string neck;

    const std::string& get(AccessorySlot slot) const;
    void set(AccessorySlot slot, const std::string& id);
    bool empty() const { return head.empty() && face.empty() && neck.empty(); }
};

class Inventory {
public:
    Inventory();                                   // possède la prairie (thème de départ) et ne porte rien

    bool owns(const std::string& id) const { return owned.count(id) > 0; }
    void add(const std::string& id) { owned.insert(id); }

    // Accessoires : porter un objet remplace celui de son emplacement. Refusé (false) si on ne le possède pas.
    bool equip(const std::string& id);
    void unequip(AccessorySlot slot);
    bool isEquipped(const std::string& id) const;
    const Equipped& getEquipped() const { return equipped; }

    // Thèmes : seulement ceux qu'on possède.
    bool selectTheme(const std::string& id);
    const std::string& getTheme() const { return theme; }

    const std::set<std::string>& getOwned() const { return owned; }

    void reset();                                  // nouvelle partie : on repart de zéro
    // Chargement d'une sauvegarde : ignore ce qui n'existe pas (ou plus) dans le catalogue.
    void restore(const std::set<std::string>& ownedIds, const Equipped& worn, const std::string& themeId);

private:
    std::set<std::string> owned;
    Equipped equipped;
    std::string theme;
};
