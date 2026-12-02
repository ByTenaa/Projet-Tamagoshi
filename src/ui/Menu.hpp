// Une liste verticale de gros boutons, utilisable à la souris (survol + clic) et au clavier
// (flèches haut / bas, Entrée). Sert au menu principal, à la pause, aux paramètres,
// au choix du mini-jeu et aux questions Oui / Non.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

struct MenuEntry {
    std::string label;
    std::string detail;                                    // petite ligne sous le titre (facultatif)
    std::string badge;                                     // petit texte doré en bas à droite, ex. "+12 pièces" (facultatif)
    std::string icon;                                      // image à gauche, ex. "ui/game_catch.png" (facultatif)
    bool enabled = true;                                   // grisé et non cliquable si false
    sf::Keyboard::Key hotkey = sf::Keyboard::Unknown;      // raccourci clavier (lettre) facultatif
    std::string hotkeyLabel;                               // texte affiché pour ce raccourci, ex. "C"
};

class MenuList {
public:
    MenuList() = default;
    MenuList(sf::FloatRect area, float itemHeight, float gap) : area(area), itemHeight(itemHeight), gap(gap) {}

    void setEntries(std::vector<MenuEntry> newEntries);
    std::vector<MenuEntry>& getEntries() { return entries; }
    const std::vector<MenuEntry>& getEntries() const { return entries; }
    void setArea(sf::FloatRect newArea) { area = newArea; }
    // Boutons côte à côte (flèches gauche / droite) au lieu d'être empilés ; chacun fait itemWidth de large.
    void setHorizontal(float itemWidth) { horizontal = true; this->itemWidth = itemWidth; }

    int getSelected() const { return selected; }
    void setSelected(int index);

    // Renvoie l'indice de l'entrée validée (clic, Entrée ou raccourci), sinon -1.
    // Les coordonnées de la souris sont celles du jeu (960 x 600), pas celles de la fenêtre.
    int handleEvent(const sf::Event& event);
    void draw(sf::RenderTarget& target, float time) const;

    sf::FloatRect rectOf(int index) const;

private:
    int indexAt(const sf::Vector2f& p) const;
    void move(int step);

    std::vector<MenuEntry> entries;
    sf::FloatRect area{0.f, 0.f, 300.f, 0.f};
    float itemHeight = 52.f;
    float gap = 12.f;
    float itemWidth = 0.f;
    bool horizontal = false;
    int selected = 0;
};
