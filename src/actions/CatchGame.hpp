// Mini-jeu « Attrape-pommes » : pendant 25 secondes, des fruits tombent du ciel ; on déplace le panier
// (flèches gauche / droite ou souris) pour les rattraper.
//   pomme rouge +1   pomme dorée +3   pomme pourrie -2
// Résultat : 18 points ou plus = victoire, 10 et plus = égalité, sinon défaite.
#pragma once

#include <random>
#include <vector>

#include "actions/MiniGame.hpp"

class CatchGame : public MiniGame {
public:
    static constexpr float Duration = 25.f;      // durée de la partie (secondes)
    static constexpr float ReadyTime = 1.5f;     // compte à rebours avant le départ
    static constexpr int WinScore = 18;
    static constexpr int DrawScore = 10;

    // Zone de jeu et panier (coordonnées de la fenêtre)
    static constexpr float FieldLeft = 200.f;
    static constexpr float FieldRight = 760.f;
    static constexpr float FieldTop = 150.f;
    static constexpr float FieldBottom = 470.f;
    static constexpr float BasketWidth = 96.f;
    static constexpr float BasketHeight = 40.f;
    static constexpr float ItemSize = 36.f;

    enum class ItemKind { Apple, Golden, Rotten };
    struct Item {
        ItemKind kind;
        float x;       // centre
        float y;       // centre
        float speed;   // pixels par seconde
    };

    CatchGame();                                  // tirages aléatoires
    explicit CatchGame(unsigned seed);            // tirages reproductibles (tests)

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& window) override;
    bool isFinished() const override { return finished; }
    MiniGameResult getResult() const override { return result; }
    MiniGameKind getKind() const override { return MiniGameKind::Catch; }

    // --- règles, accessibles pour les tests ---
    static int pointsFor(ItemKind kind);
    static MiniGameResult resultForScore(int score);
    void spawn(ItemKind kind, float x, float speed);          // fait apparaître un fruit en haut de la zone
    void setBasketX(float x);
    float getBasketX() const { return basketX; }
    float basketTop() const { return FieldBottom - BasketHeight - 4.f; }
    int getScore() const { return score; }
    bool isPlaying() const { return phase == Phase::Playing; }
    float getTimeLeft() const;
    const std::vector<Item>& getItems() const { return items; }

private:
    enum class Phase { Ready, Playing, ShowFinal };

    void moveBasket(float dt);
    void spawnRandom();
    void updateItems(float dt);

    Phase phase = Phase::Ready;
    float timer = 0.f;             // temps écoulé dans la phase en cours
    float spawnTimer = 0.f;
    int score = 0;
    float basketX = (FieldLeft + FieldRight) / 2.f;
    bool leftHeld = false;
    bool rightHeld = false;
    std::vector<Item> items;
    bool finished = false;
    MiniGameResult result = MiniGameResult::Lose;
    std::mt19937 rng;
};
