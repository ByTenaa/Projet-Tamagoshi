// Les actions du joueur : nourrir, nettoyer, jouer (un mini-jeu au choix), déranger la créature.
// (énoncé §5, diagramme 06)
#pragma once

#include <memory>

#include "actions/MiniGame.hpp"
#include "actions/MiniGameKind.hpp"
#include "model/Creature.hpp"

// Ce qui se passe quand on clique sur la créature : un câlin, ou une morsure si elle a faim.
enum class PokeResult { Pet, Bite };

class ActionController {
public:
    void feed(Creature& creature);                       // Nourrir
    void clean(Creature& creature);                      // Nettoyer
    std::unique_ptr<MiniGame> startPlay();               // le chifoumi (comme sur le diagramme)
    std::unique_ptr<MiniGame> startPlay(MiniGameKind kind);   // n'importe quel mini-jeu
    void endPlay(Creature& creature, MiniGameResult result);   // le résultat agit sur le bonheur

    // Pièces gagnées pour un résultat : gain de base (victoire / égalité / défaite) x facteur du jeu.
    static int reward(MiniGameKind kind, MiniGameResult result);
    // Déranger la créature : elle mord si elle a faim (bonheur en baisse), sinon c'est un câlin.
    PokeResult poke(Creature& creature);
};
