// Mini-jeu « Memory » : 12 cartes face cachée, 6 paires de dessins. On retourne deux cartes à la fois ;
// si elles sont identiques elles restent visibles, sinon elles se recachent. Moins on fait de coups, mieux c'est.
// Résultat : 10 coups ou moins = victoire, 14 coups ou moins = égalité, sinon défaite.
#pragma once

#include <array>
#include <random>

#include "actions/MiniGame.hpp"

class MemoryGame : public MiniGame {
public:
    static constexpr int Columns = 4;
    static constexpr int Rows = 3;
    static constexpr int CardCount = Columns * Rows;
    static constexpr int PairCount = CardCount / 2;
    static constexpr int WinMoves = 10;
    static constexpr int DrawMoves = 14;
    static constexpr float MismatchDelay = 0.8f;     // temps pendant lequel on voit les 2 cartes différentes
    static constexpr float WinDelay = 0.9f;          // pause avant l'écran de fin

    MemoryGame();                                    // mélange aléatoire
    explicit MemoryGame(unsigned seed);              // mélange reproductible (tests)

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& window) override;
    bool isFinished() const override { return finished; }
    MiniGameResult getResult() const override { return resultForMoves(moves); }
    MiniGameKind getKind() const override { return MiniGameKind::Memory; }

    // --- règles, accessibles pour les tests ---
    static MiniGameResult resultForMoves(int moves);
    bool flip(int index);                            // retourne une carte ; false si le coup est refusé
    int getSymbol(int index) const { return symbols[static_cast<std::size_t>(index)]; }
    bool isFaceUp(int index) const;                  // visible (appariée ou en cours de comparaison)
    bool isMatched(int index) const { return matched[static_cast<std::size_t>(index)]; }
    int getMoves() const { return moves; }
    int getMatchedPairs() const { return pairsFound; }
    bool isLocked() const { return lockTimer > 0.f; }
    bool isAllFound() const { return pairsFound == PairCount; }

private:
    static sf::FloatRect cardRect(int index);
    int cardAt(const sf::Vector2f& p) const;         // carte sous le point, ou -1

    std::array<int, CardCount> symbols{};            // quel dessin (0..5) sur chaque carte
    std::array<bool, CardCount> matched{};
    int first = -1;                                  // 1re carte retournée du coup en cours
    int second = -1;                                 // 2e carte (pendant l'affichage de l'erreur)
    float lockTimer = 0.f;
    int moves = 0;
    int pairsFound = 0;
    int cursor = 0;                                  // carte sélectionnée au clavier
    float endTimer = 0.f;
    bool showFinal = false;
    bool finished = false;
    sf::Vector2f mouse{0.f, 0.f};
    std::mt19937 rng;
};
