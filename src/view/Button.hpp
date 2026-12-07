// Button : un gros bouton du jeu (icône, texte, touche du clavier), qui se soulève au survol.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "view/Assets.hpp"

class Button {
public:
    Button(std::string label, std::string iconFile, std::string key, sf::FloatRect rect, sf::Color color);

    bool contains(sf::Vector2f point) const { return rect.contains(point); }
    void setHovered(bool on) { hovered = on; }
    void draw(sf::RenderTarget& target, Assets& assets) const;

private:
    std::string label;
    std::string iconFile;
    std::string key;
    sf::FloatRect rect;
    sf::Color color;
    bool hovered = false;
};
