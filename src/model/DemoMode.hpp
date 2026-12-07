// DemoMode : les outils pour montrer le jeu vite (accélérer le temps, régler les jauges, forcer l'évolution...).
#pragma once

#include "model/GameSession.hpp"

class DemoMode {
public:
    void toggle(GameSession& session);   // en sortant : vitesse x1, la créature peut de nouveau mourir
    bool isActive() const { return active; }

    void speedUp(GameSession& session);                          // x1 -> x5 -> x20 -> x100 -> x1
    void shiftTime(GameSession& session, float seconds);         // l'âge suit ; jamais sous 0
    void changeNeed(GameSession& session, NeedKind kind, float delta);
    void setAllNeeds(GameSession& session, float value);
    void forceEvolution(GameSession& session);                   // avec les pièces, comme une vraie
    void reset(GameSession& session);                            // créature neuve (même nom, même espèce), pièces gardées
    void addCoins(GameSession& session, int delta);              // jamais sous 0

private:
    bool active = false;
};
