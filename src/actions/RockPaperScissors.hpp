// Mini-jeu : Chifoumi (pierre, feuille, ciseaux) contre le monstre, en 3 manches.
// Victoire = plus de manches gagnées que l'adversaire ; égalité possible.
// (énoncé §6, diagramme 06)
#pragma once

#include <random>

#include "actions/MiniGame.hpp"

enum class Choice { Rock, Paper, Scissors };

class RockPaperScissors : public MiniGame {
public:
    static constexpr int TotalRounds = 3;

    RockPaperScissors();                      // tirages aléatoires
    explicit RockPaperScissors(unsigned seed);// tirages reproductibles (tests)

    // Règle du jeu : +1 si 'player' bat 'ai', -1 s'il perd, 0 si égalité.
    static int compare(Choice player, Choice ai);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& window) override;
    bool isFinished() const override { return finished; }
    MiniGameResult getResult() const override { return result; }
    MiniGameKind getKind() const override { return MiniGameKind::RockPaperScissors; }

    int getRound() const { return round; }
    int getPlayerScore() const { return playerScore; }
    int getAiScore() const { return aiScore; }

private:
    enum class Phase { WaitingChoice, Reveal, ShowFinal };

    void play(Choice choice);                 // joue une manche
    void drawChoiceButtons(sf::RenderTarget& window);
    void drawReveal(sf::RenderTarget& window);
    void drawFinal(sf::RenderTarget& window);
    static sf::FloatRect choiceRect(int index);

    Choice playerChoice = Choice::Rock;
    Choice aiChoice = Choice::Rock;
    int round = 1;                            // manche en cours : 1, 2 ou 3
    int playerScore = 0;
    int aiScore = 0;
    int lastOutcome = 0;                      // résultat de la dernière manche (+1 / 0 / -1)

    Phase phase = Phase::WaitingChoice;
    float timer = 0.f;
    bool finished = false;
    MiniGameResult result = MiniGameResult::Draw;
    sf::Vector2f mouse{0.f, 0.f};             // dernière position de la souris (en coordonnées du jeu)
    std::mt19937 rng;
};
