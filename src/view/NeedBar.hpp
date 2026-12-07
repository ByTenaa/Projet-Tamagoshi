// NeedBar : la jauge d'un besoin (icône, nom, barre colorée, valeur) ; clignote en rouge quand elle est presque vide.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "view/Assets.hpp"

class NeedBar {
public:
    NeedBar(std::string label, std::string iconFile, sf::Vector2f position, sf::Color color);
    void draw(sf::RenderTarget& target, Assets& assets, float value, float time) const;

private:
    std::string label;
    std::string iconFile;
    sf::Vector2f position;
    sf::Color color;
};
