// GameClock : le temps de jeu, qui avance comme le temps réel multiplié par une vitesse (x1 hors mode démo).
#pragma once

class GameClock {
public:
    float advance(float realDt);   // avance et renvoie le dt de jeu (realDt x vitesse)

    float getGameTime() const { return gameTime; }
    void setGameTime(float seconds);   // jamais négatif
    float getScale() const { return scale; }
    void setScale(float newScale) { scale = newScale; }

private:
    float gameTime = 0.f;
    float scale = 1.f;
};
