// L'horloge du jeu : transforme le temps RÉEL en temps de JEU.
// Le mode démo l'accélère ou la règle à la main. (énoncé §8 et §9, diagramme 04)
#pragma once

class GameClock {
public:
    // Appelée à chaque image avec le temps réel écoulé.
    // Fait avancer le temps de jeu et RETOURNE le temps de jeu écoulé (dt * timeScale).
    float update(float realDt);

    float getGameTime() const { return gameSeconds; }   // secondes de jeu depuis le début
    void setGameTime(float t);                          // saute à un instant donné (>= 0)
    float getTimeScale() const { return timeScale; }
    void setTimeScale(float s);                         // 1 = temps normal, 20 = 20x plus vite

private:
    float gameSeconds = 0.f;
    float timeScale = 1.f;
};
