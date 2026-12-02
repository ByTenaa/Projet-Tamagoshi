// Mini-jeu « Écho » : quatre pavés de couleur s'allument dans un certain ordre ; il faut répéter la suite
// (clic sur les pavés ou flèches du clavier). À chaque manche réussie, la suite s'allonge d'un pavé.
// Résultat : 7 manches réussies ou plus = victoire, 4 et plus = égalité, sinon défaite. 8 manches au maximum.
#pragma once

#include <random>
#include <vector>

#include "actions/MiniGame.hpp"

class EchoGame : public MiniGame {
public:
    static constexpr int MaxRounds = 8;
    static constexpr int WinRounds = 7;
    static constexpr int DrawRounds = 4;
    static constexpr float IntroTime = 1.0f;
    static constexpr float StepOn = 0.45f;          // un pavé reste allumé 0,45 s ...
    static constexpr float StepPeriod = 0.65f;      // ... et on passe au suivant toutes les 0,65 s
    static constexpr float PressGlow = 0.25f;
    static constexpr float SuccessTime = 0.7f;
    static constexpr float FailTime = 1.1f;

    enum Pad { Up = 0, Right = 1, Down = 2, Left = 3 };

    EchoGame();                                      // suite aléatoire
    explicit EchoGame(unsigned seed);                // suite reproductible (tests)

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& window) override;
    bool isFinished() const override { return finished; }
    MiniGameResult getResult() const override { return resultForRounds(completed); }
    MiniGameKind getKind() const override { return MiniGameKind::Echo; }

    // --- règles, accessibles pour les tests ---
    static MiniGameResult resultForRounds(int completedRounds);
    void press(int pad);                             // le joueur appuie sur un pavé (ignoré hors de son tour)
    const std::vector<int>& getSequence() const { return sequence; }
    int getCompletedRounds() const { return completed; }
    bool isWaitingForInput() const { return phase == Phase::Waiting; }
    bool hasFailed() const { return failed; }
    bool isShowingResult() const { return phase == Phase::ShowFinal; }

private:
    enum class Phase { Intro, Showing, Waiting, Success, Failed, ShowFinal };

    static sf::FloatRect padRect(int pad);
    int padAt(const sf::Vector2f& p) const;
    void extendSequence();
    int litPad() const;                              // pavé allumé en ce moment (-1 si aucun)

    std::vector<int> sequence;
    Phase phase = Phase::Intro;
    float timer = 0.f;
    int inputIndex = 0;
    int completed = 0;
    int pressedPad = -1;
    float pressTimer = 0.f;
    int wrongPad = -1;                               // pavé qu'il aurait fallu presser
    bool failed = false;
    bool finished = false;
    sf::Vector2f mouse{0.f, 0.f};
    std::mt19937 rng;
};
