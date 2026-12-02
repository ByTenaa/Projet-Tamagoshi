// Mode démo : outils de TEST et de PRÉSENTATION, séparés du jeu normal. (énoncé §9, diagramme 07)
//   - accélérer le temps          - modifier le temps manuellement
//   - modifier les besoins        - forcer une évolution
// Activable / désactivable à tout moment avec F1 (ou Tab).
//
// DemoMode ne possède rien : il AGIT sur l'horloge, la créature et le gestionnaire d'évolution
// qu'on lui passe en paramètre (c'est le sens des flèches "agit sur" du diagramme).
#pragma once

#include <SFML/Window/Event.hpp>

#include "economy/Wallet.hpp"
#include "model/Creature.hpp"
#include "time/EvolutionManager.hpp"
#include "time/GameClock.hpp"

class DemoMode {
public:
    void toggle() { active = !active; }
    bool isActive() const { return active; }

    // --- Accélérer / régler le temps -------------------------------------------------
    void speedUp(GameClock& clock);                          // x1 -> x5 -> x20 -> x100 -> x1
    void setGameTime(GameClock& clock, float t);             // saute à l'instant t (en secondes de jeu)

    // --- Modifier les besoins ------------------------------------------------------------
    void setNeed(Creature& creature, NeedKind need, float value);

    // --- Évolution et scénarios de test ----------------------------------------------------
    void triggerEvolution(EvolutionManager& manager, Creature& creature);
    void resetScenario(Creature& creature, GameClock& clock);   // nouvelle créature, temps à 0, vitesse x1

    // Lit les touches de la démo (n'agit que si le mode est actif, sauf F1/Tab qui le bascule).
    void handleEvent(const sf::Event& event, GameClock& clock, Creature& creature, EvolutionManager& manager);
    // Pareil, avec en plus G : +100 pièces (Maj + G : -100) pour tester la boutique sans jouer.
    void handleEvent(const sf::Event& event, GameClock& clock, Creature& creature, EvolutionManager& manager, Wallet& wallet);

private:
    void shiftTime(GameClock& clock, Creature& creature, float delta);   // temps de jeu ET âge avancent ensemble
    void adjustNeed(Creature& creature, NeedKind need, float delta);

    bool active = false;
};
