// MiniGame : ce que tout mini-jeu sait dire (est-il fini ? gagné ? combien rapporte-t-il ?), sans affichage.
#pragma once

enum class MiniGameResult { Win, Draw, Lose };

class MiniGame {
public:
    virtual ~MiniGame() = default;

    virtual void update(float dt) = 0;           // dt réel : les délais d'affichage du jeu
    virtual bool isOver() const = 0;
    virtual MiniGameResult result() const = 0;   // valable quand isOver()
    virtual float coinFactor() const = 0;        // multiplie le gain de pièces de base
};
