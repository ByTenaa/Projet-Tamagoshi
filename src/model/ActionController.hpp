// ActionController : applique à la créature les effets des actions du joueur (nourrir, laver, jouer, cliquer).
#pragma once

#include "model/Creature.hpp"
#include "model/MiniGame.hpp"

// Résultat d'un clic sur la patate
enum class PokeResult {
    Hug,      // câlin (des cœurs)
    Bite,     // elle a faim et elle mord : bonheur -4
    Ignored   // trop tôt après le clic précédent, ou patate morte
};

class ActionController {
public:
    void feed(Creature& creature) const;    // les pièces sont gérées par GameSession
    void clean(Creature& creature) const;
    void endPlay(Creature& creature, MiniGameResult result) const;
    PokeResult poke(Creature& creature);
    void update(float realDt);              // délai entre deux clics, en temps réel

private:
    float pokeCooldown = 0.f;
};
