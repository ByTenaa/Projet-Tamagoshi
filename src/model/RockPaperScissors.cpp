#include "model/RockPaperScissors.hpp"

#include <algorithm>

RockPaperScissors::RockPaperScissors(unsigned seed) : rng(seed) {}

bool RockPaperScissors::play(Hand hand) {
    if (isRevealing() || roundsPlayed >= cfg::RpsRounds) return false;
    playerHand = hand;
    petHand = static_cast<Hand>(rng() % 3);
    lastRound = judge(hand, *petHand);
    if (lastRound == MiniGameResult::Win) ++playerScore;
    if (lastRound == MiniGameResult::Lose) ++petScore;
    ++roundsPlayed;
    revealTimer = cfg::RpsRevealDuration;
    return true;
}

void RockPaperScissors::update(float dt) {
    revealTimer = std::max(0.f, revealTimer - dt);
}

bool RockPaperScissors::isOver() const {
    return roundsPlayed >= cfg::RpsRounds && !isRevealing();
}

MiniGameResult RockPaperScissors::result() const {
    if (playerScore > petScore) return MiniGameResult::Win;
    if (playerScore == petScore) return MiniGameResult::Draw;
    return MiniGameResult::Lose;
}

int RockPaperScissors::getRound() const {
    return std::min(cfg::RpsRounds, roundsPlayed + (isRevealing() ? 0 : 1));
}

MiniGameResult RockPaperScissors::judge(Hand player, Hand pet) {
    // Rock=0, Paper=1, Scissors=2 : chaque main bat celle qui la précède (en boucle)
    const int diff = (static_cast<int>(player) - static_cast<int>(pet) + 3) % 3;
    if (diff == 0) return MiniGameResult::Draw;
    return diff == 1 ? MiniGameResult::Win : MiniGameResult::Lose;
}
