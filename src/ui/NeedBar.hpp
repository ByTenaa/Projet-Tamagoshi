// Une barre de jauge (icône + nom + barre + valeur). (énoncé §3, diagramme 08)
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "model/Need.hpp"

class NeedBar {
public:
    NeedBar(std::string label, std::string iconFile, sf::Vector2f position, sf::Color color);

    // Lit la valeur du besoin et dessine la barre correspondante.
    void draw(sf::RenderTarget& window, const Need& need) const;

private:
    std::string label;      // "FAIM"
    std::string iconFile;   // "ui/gauge_hunger.png"
    sf::Vector2f position;  // coin haut-gauche de la ligne
    sf::Color color;        // couleur de remplissage
    sf::Clock blink;        // pour faire clignoter une jauge presque vide
};
