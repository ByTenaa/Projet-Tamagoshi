// Un bouton cliquable de l'interface (Nourrir / Nettoyer / Jouer). (énoncé §3, diagramme 08)
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

class Button {
public:
    Button(std::string label, std::string iconFile, std::string keyHint, sf::FloatRect bounds, sf::Color color);

    bool isClicked(sf::Vector2f mousePos) const { return enabled && bounds.contains(mousePos); }
    void draw(sf::RenderTarget& window) const;

    void setHovered(bool h) { hovered = h; }
    void setEnabled(bool e) { enabled = e; }
    bool contains(sf::Vector2f p) const { return bounds.contains(p); }

private:
    std::string label;      // "Nourrir"
    std::string iconFile;   // "ui/action_feed.png"
    std::string keyHint;    // "N" (raccourci clavier affiché)
    sf::FloatRect bounds;   // zone cliquable
    sf::Color color;
    bool hovered = false;
    bool enabled = true;
};
