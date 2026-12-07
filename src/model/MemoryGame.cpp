#include "model/MemoryGame.hpp"

#include <random>
#include <utility>

MemoryGame::MemoryGame(unsigned seed) {
    const int count = cfg::MemoryColumns * cfg::MemoryRows;
    for (int i = 0; i < count; ++i) cards.push_back({i / 2});

    // Mélange de Fisher-Yates écrit à la main : std::shuffle ne donne pas le même ordre partout
    std::mt19937 rng(seed);
    for (std::size_t i = cards.size() - 1; i > 0; --i) {
        const std::size_t j = rng() % (i + 1);
        std::swap(cards[i], cards[j]);
    }
}

bool MemoryGame::flip(std::size_t index) {
    if (index >= cards.size() || mismatchTimer > 0.f) return false;
    MemoryCard& card = cards[index];
    if (card.faceUp || card.matched) return false;

    card.faceUp = true;
    if (!first) {
        first = index;
        return true;
    }

    ++moves;
    MemoryCard& other = cards[*first];
    if (other.symbol == card.symbol) {
        other.matched = card.matched = true;
        first.reset();
        if (allMatched()) endTimer = cfg::MemoryEndDelay;
    } else {
        second = index;
        mismatchTimer = cfg::MemoryMismatchDelay;
    }
    return true;
}

void MemoryGame::update(float dt) {
    if (mismatchTimer > 0.f) {
        mismatchTimer -= dt;
        if (mismatchTimer <= 0.f) {   // la paire ratée se retourne
            mismatchTimer = 0.f;
            cards[*first].faceUp = false;
            cards[*second].faceUp = false;
            first.reset();
            second.reset();
        }
    }
    if (endTimer > 0.f) endTimer -= dt;
}

bool MemoryGame::isOver() const {
    return allMatched() && endTimer <= 0.f;
}

MiniGameResult MemoryGame::result() const {
    return resultFor(moves);
}

bool MemoryGame::allMatched() const {
    for (const MemoryCard& card : cards)
        if (!card.matched) return false;
    return true;
}

MiniGameResult MemoryGame::resultFor(int moves) {
    if (moves <= cfg::MemoryWinMoves) return MiniGameResult::Win;
    if (moves <= cfg::MemoryDrawMoves) return MiniGameResult::Draw;
    return MiniGameResult::Lose;
}
