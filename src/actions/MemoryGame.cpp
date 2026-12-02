#include "actions/MemoryGame.hpp"

#include <algorithm>
#include <numeric>
#include <string>

#include "actions/MiniGameUI.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

constexpr float CardSize = 96.f;
constexpr float CardGap = 12.f;
constexpr float GridLeft = 480.f - (4 * CardSize + 3 * CardGap) / 2.f;
constexpr float GridTop = 150.f;

const char* symbolFile(int symbol) {
    static const char* files[] = {"ui/action_feed.png", "ui/action_clean.png", "ui/action_play.png",
                                  "ui/heart.png",       "ui/sun.png",          "ui/state_thriving.png"};
    return files[symbol % 6];
}

}  // namespace

MemoryGame::MemoryGame() : rng(std::random_device{}()) {
    for (int i = 0; i < CardCount; ++i) symbols[static_cast<std::size_t>(i)] = i / 2;
    std::shuffle(symbols.begin(), symbols.end(), rng);
}

MemoryGame::MemoryGame(unsigned seed) : rng(seed) {
    for (int i = 0; i < CardCount; ++i) symbols[static_cast<std::size_t>(i)] = i / 2;
    std::shuffle(symbols.begin(), symbols.end(), rng);
}

MiniGameResult MemoryGame::resultForMoves(int moves) {
    if (moves <= WinMoves) return MiniGameResult::Win;
    if (moves <= DrawMoves) return MiniGameResult::Draw;
    return MiniGameResult::Lose;
}

sf::FloatRect MemoryGame::cardRect(int index) {
    const int col = index % Columns;
    const int row = index / Columns;
    return {GridLeft + static_cast<float>(col) * (CardSize + CardGap), GridTop + static_cast<float>(row) * (CardSize + CardGap),
            CardSize, CardSize};
}

int MemoryGame::cardAt(const sf::Vector2f& p) const {
    for (int i = 0; i < CardCount; ++i) {
        if (cardRect(i).contains(p)) return i;
    }
    return -1;
}

bool MemoryGame::isFaceUp(int index) const { return isMatched(index) || index == first || index == second; }

bool MemoryGame::flip(int index) {
    if (index < 0 || index >= CardCount) return false;
    if (showFinal || isAllFound() || isLocked() || isMatched(index) || index == first) return false;

    if (first < 0) {                                  // 1re carte du coup
        first = index;
        return true;
    }
    second = index;                                   // 2e carte : le coup est joué
    ++moves;
    if (getSymbol(first) == getSymbol(second)) {
        matched[static_cast<std::size_t>(first)] = true;
        matched[static_cast<std::size_t>(second)] = true;
        ++pairsFound;
        first = second = -1;
        if (isAllFound()) endTimer = WinDelay;
    } else {
        lockTimer = MismatchDelay;                    // on laisse le temps de mémoriser les deux cartes
    }
    return true;
}

void MemoryGame::handleEvent(const sf::Event& event) {
    switch (event.type) {
        case sf::Event::MouseMoved: {
            mouse = {static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y)};
            const int c = cardAt(mouse);
            if (c >= 0) cursor = c;
            break;
        }
        case sf::Event::MouseButtonPressed:
            if (event.mouseButton.button != sf::Mouse::Left) break;
            if (showFinal) {
                finished = true;
            } else {
                const int c = cardAt({static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y)});
                if (c >= 0) {
                    cursor = c;
                    flip(c);
                }
            }
            break;
        case sf::Event::KeyPressed: {
            const auto k = event.key.code;
            if (showFinal) {
                if (k == sf::Keyboard::Enter || k == sf::Keyboard::Space) finished = true;
                break;
            }
            int col = cursor % Columns, row = cursor / Columns;
            if (k == sf::Keyboard::Left) col = (col + Columns - 1) % Columns;
            if (k == sf::Keyboard::Right) col = (col + 1) % Columns;
            if (k == sf::Keyboard::Up) row = (row + Rows - 1) % Rows;
            if (k == sf::Keyboard::Down) row = (row + 1) % Rows;
            cursor = row * Columns + col;
            if (k == sf::Keyboard::Enter || k == sf::Keyboard::Space) flip(cursor);
            break;
        }
        default: break;
    }
}

void MemoryGame::update(float dt) {
    if (lockTimer > 0.f) {
        lockTimer -= dt;
        if (lockTimer <= 0.f) {                       // les deux cartes se recachent
            lockTimer = 0.f;
            first = second = -1;
        }
    }
    if (isAllFound() && !showFinal) {
        endTimer -= dt;
        if (endTimer <= 0.f) showFinal = true;
    }
}

void MemoryGame::draw(sf::RenderTarget& window) {
    minigame_ui::frame(window, {160.f, 70.f, 640.f, 460.f}, "MEMORY");

    if (showFinal) {
        const MiniGameResult r = getResult();
        minigame_ui::resultScreen(window, r, "Paires trouvées en " + std::to_string(moves) + " coups",
                                  r == MiniGameResult::Win ? "Quelle mémoire d'éléphant !"
                                  : r == MiniGameResult::Draw ? "Pas mal, elle s'est bien amusée."
                                                             : "Il y a eu un peu de désordre, mais elle a ri.",
                                  150.f);
        return;
    }

    draw::text(window, "Coups : " + std::to_string(moves), Font::Text, 34, draw::col::Ink, 270.f, 104.f);
    draw::text(window, "Paires : " + std::to_string(pairsFound) + " / " + std::to_string(PairCount), Font::Text, 34,
               draw::col::Ink, 690.f, 104.f, Align::Right);

    for (int i = 0; i < CardCount; ++i) {
        sf::FloatRect r = cardRect(i);
        const bool up = isFaceUp(i);
        const bool hover = i == cursor;
        if (hover && !up) r.top -= 3.f;
        if (up) {
            draw::panel(window, r, isMatched(i) ? sf::Color(214, 244, 214) : draw::col::Cream,
                        isMatched(i) ? sf::Color(60, 160, 80) : draw::col::Ink, 4.f);
            draw::icon(window, Resources::texture(symbolFile(getSymbol(i))), r.left + (CardSize - 64.f) / 2.f,
                       r.top + (CardSize - 64.f) / 2.f, 4.f);
        } else {
            draw::panel(window, r, hover ? sf::Color(170, 130, 240) : sf::Color(140, 100, 220), draw::col::Ink, 4.f);
            draw::text(window, "?", Font::Pixel, 32, sf::Color(255, 255, 255, 200), r.left + CardSize / 2.f,
                       r.top + CardSize / 2.f - 16.f, Align::Center);
        }
    }
    minigame_ui::hint(window, "Clique sur 2 cartes.   Échap : abandonner", 488.f);
}
