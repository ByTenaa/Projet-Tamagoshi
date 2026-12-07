// MemoryGame : le memory de 12 cartes (6 paires) ; moins on fait de coups, mieux c'est.
#pragma once

#include <cstddef>
#include <optional>
#include <vector>

#include "Config.hpp"
#include "model/MiniGame.hpp"

struct MemoryCard {
    int symbol = 0;   // 0 à 5 : deux cartes par symbole
    bool faceUp = false;
    bool matched = false;
};

class MemoryGame : public MiniGame {
public:
    explicit MemoryGame(unsigned seed);   // même graine = même placement

    bool flip(std::size_t index);   // false : carte déjà visible, ou une paire ratée est encore montrée
    void update(float dt) override;
    bool isOver() const override;   // toutes les paires trouvées, et la dernière a été vue
    MiniGameResult result() const override;
    float coinFactor() const override { return cfg::MemoryCoinFactor; }

    const std::vector<MemoryCard>& getCards() const { return cards; }
    int getMoves() const { return moves; }   // un coup = deux cartes retournées
    bool allMatched() const;
    static MiniGameResult resultFor(int moves);

private:
    std::vector<MemoryCard> cards;
    std::optional<std::size_t> first;    // 1re carte du coup en cours
    std::optional<std::size_t> second;   // 2e carte d'une paire ratée (encore visible)
    float mismatchTimer = 0.f;
    float endTimer = 0.f;
    int moves = 0;
};
