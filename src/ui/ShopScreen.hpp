// L'écran de la boutique : trois onglets (accessoires, boosts, décors), la liste des objets, et à droite
// le monstre qui ESSAIE l'objet choisi avant qu'on l'achète. Cette classe n'achète rien elle-même :
// elle renvoie Command::Activate et c'est Game qui appelle Shop::buy / Shop::toggle.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "economy/Wallet.hpp"
#include "shop/Catalog.hpp"
#include "shop/Inventory.hpp"

class ShopScreen {
public:
    enum class Command { None, Close, Activate };

    void open();                                              // revient sur le 1er onglet, 1er objet
    Command handleEvent(const sf::Event& event);              // clics, flèches, Entrée, Échap (ou S)
    void update(float dt);
    void draw(sf::RenderTarget& target, const Wallet& wallet, const Inventory& inventory, float time) const;

    const ShopItem* getSelected() const;                      // nullptr si l'onglet est vide

    // Ce que la créature et le décor doivent montrer pendant la boutique : ce qu'on possède déjà,
    // plus l'objet choisi (essayé, même s'il n'est pas encore acheté).
    std::string previewTheme(const Inventory& inventory) const;
    Equipped previewEquipped(const Inventory& inventory) const;

    // Petit message en haut à droite (« Acheté ! », « Pas assez de pièces »...).
    void setStatus(const std::string& utf8, bool good);

    // Où la créature se tient pendant la boutique (décalage par rapport au centre de la fenêtre).
    static constexpr float PreviewOffsetX = 250.f;

private:
    enum class Tab { Accessories, Boosts, Themes };
    static constexpr int TabCount = 3;
    static constexpr int VisibleRows = 8;

    std::vector<const ShopItem*> items() const;
    sf::FloatRect tabRect(int index) const;
    sf::FloatRect rowRect(int visibleIndex) const;
    sf::FloatRect buttonRect() const;
    int rowAt(sf::Vector2f p) const;
    void select(int index);
    void switchTab(int step);

    int tab = 0;
    int selected[TabCount] = {0, 0, 0};
    int scroll[TabCount] = {0, 0, 0};
    sf::Vector2f mouse{-1.f, -1.f};

    std::string status;
    bool statusGood = true;
    float statusTimer = 0.f;
};
