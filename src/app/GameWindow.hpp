// GameWindow : la fenêtre ; l'image reste en 960 x 600 (bandes noires en plein écran), F11 bascule le plein écran.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "view/Assets.hpp"

class GameWindow {
public:
    explicit GameWindow(Assets& assets);

    bool isOpen() const { return window.isOpen(); }
    bool pollEvent(sf::Event& event) { return window.pollEvent(event); }
    // Traite ce qui concerne la fenêtre (F11, redimensionnement) et renvoie false si l'évènement s'arrête là.
    // Sinon, la position de la souris est ramenée dans l'image logique de 960 x 600.
    bool prepare(sf::Event& event);

    sf::RenderTarget& beginFrame();            // efface l'image
    void capture(const std::string& file);     // enregistre l'image en cours (scénarios de test)
    void endFrame() { window.display(); }
    void close() { window.close(); }

private:
    void create();
    void updateView();
    sf::Vector2i toLogical(int x, int y) const;

    Assets& assets;
    sf::RenderWindow window;
    sf::View view;
    bool fullscreen = false;
};
