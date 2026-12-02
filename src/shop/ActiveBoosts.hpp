// Les boosts temporaires en cours (potion de lenteur, trèfle). Le temps est du temps de JEU :
// en mode démo (temps accéléré), ils s'écoulent donc plus vite, comme tout le reste.
#pragma once

#include "shop/Catalog.hpp"

class ActiveBoosts {
public:
    void update(float gameDt);                       // fait baisser les minuteurs
    void activate(BoostEffect effect);               // ajoute la durée du boost (acheter deux fois = cumuler)

    float getSlowRemaining() const { return slowLeft; }
    float getLuckyRemaining() const { return luckyLeft; }
    float getDecayFactor() const;                    // 0,5 pendant la potion, sinon 1
    int getCoinMultiplier() const;                   // 2 pendant le trèfle, sinon 1

    void set(float slowSeconds, float luckySeconds); // chargement d'une sauvegarde
    void clear() { set(0.f, 0.f); }

private:
    float slowLeft = 0.f;
    float luckyLeft = 0.f;
};
