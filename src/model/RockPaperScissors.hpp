// RockPaperScissors : le chifoumi en 3 manches contre la créature (règles et score, sans affichage).
#pragma once

#include <optional>
#include <random>

#include "Config.hpp"
#include "model/MiniGame.hpp"

enum class Hand { Rock, Paper, Scissors };   // pierre, feuille, ciseaux

class RockPaperScissors : public MiniGame {
public:
    explicit RockPaperScissors(unsigned seed);

    bool play(Hand hand);   // false : on montre encore la manche précédente, ou la partie est finie
    void update(float dt) override;
    bool isOver() const override;
    MiniGameResult result() const override;
    float coinFactor() const override { return cfg::RpsCoinFactor; }

    bool isRevealing() const { return revealTimer > 0.f; }
    float getRevealElapsed() const { return cfg::RpsRevealDuration - revealTimer; }
    int getRound() const;   // manche affichée, de 1 à 3
    int getPlayerScore() const { return playerScore; }
    int getPetScore() const { return petScore; }
    std::optional<Hand> getPlayerHand() const { return playerHand; }
    std::optional<Hand> getPetHand() const { return petHand; }
    MiniGameResult getLastRound() const { return lastRound; }

    static MiniGameResult judge(Hand player, Hand pet);   // du point de vue du joueur

private:
    std::mt19937 rng;   // même graine = mêmes mains : les tests peuvent rejouer une partie
    int roundsPlayed = 0;
    int playerScore = 0;
    int petScore = 0;
    float revealTimer = 0.f;
    std::optional<Hand> playerHand;
    std::optional<Hand> petHand;
    MiniGameResult lastRound = MiniGameResult::Draw;
};
