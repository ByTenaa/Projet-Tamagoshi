// Classe ABSTRAITE d'un mini-jeu : Game ne connaît que cette interface, il pourra donc
// faire tourner n'importe quel mini-jeu (Chifoumi aujourd'hui, Morpion demain...).
// (énoncé §6, diagramme 06)
#pragma once

#include <SFML/Graphics.hpp>

#include "actions/MiniGameKind.hpp"
#include "actions/MiniGameResult.hpp"

class MiniGame {
public:
    virtual ~MiniGame() = default;

    virtual void handleEvent(const sf::Event& event) = 0;   // clics, touches
    virtual void update(float dt) = 0;                       // temps réel
    virtual void draw(sf::RenderTarget& window) = 0;
    virtual bool isFinished() const = 0;                     // le joueur a vu le résultat et peut revenir au jeu
    virtual MiniGameResult getResult() const = 0;            // valable une fois isFinished()
    virtual MiniGameKind getKind() const = 0;                // quel jeu est-ce ? (pour calculer les pièces gagnées)
};
