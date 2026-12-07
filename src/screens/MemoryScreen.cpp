#include "screens/MemoryScreen.hpp"

#include <random>

#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
constexpr float CardSize = 96.f, Gap = 12.f, GridTop = 150.f;
const char* const Symbols[] = {"ui/action_feed.png", "ui/action_clean.png", "ui/action_play.png",
                               "ui/heart.png",       "ui/sun.png",          "ui/state_thriving.png"};
}  // namespace

MemoryScreen::MemoryScreen(Context& ctx) : MiniGameScreen(ctx, "MEMORY"), memory(std::random_device{}()) {}

sf::FloatRect MemoryScreen::cardRect(int index) {
    const float gridW = cfg::MemoryColumns * CardSize + (cfg::MemoryColumns - 1) * Gap;
    const float left = 480.f - gridW / 2.f;
    const int column = index % cfg::MemoryColumns;
    const int row = index / cfg::MemoryColumns;
    return {left + static_cast<float>(column) * (CardSize + Gap), GridTop + static_cast<float>(row) * (CardSize + Gap),
            CardSize, CardSize};
}

void MemoryScreen::handleGameEvent(const sf::Event& event) {
    const int count = cfg::MemoryColumns * cfg::MemoryRows;
    if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f p(float(event.mouseButton.x), float(event.mouseButton.y));
        for (int i = 0; i < count; ++i)
            if (cardRect(i).contains(p)) memory.flip(static_cast<std::size_t>(i));
        return;
    }
    if (event.type != sf::Event::KeyPressed) return;
    keyboardUsed = true;
    switch (event.key.code) {
        case sf::Keyboard::Left: cursor = (cursor + count - 1) % count; break;
        case sf::Keyboard::Right: cursor = (cursor + 1) % count; break;
        case sf::Keyboard::Up: cursor = (cursor + count - cfg::MemoryColumns) % count; break;
        case sf::Keyboard::Down: cursor = (cursor + cfg::MemoryColumns) % count; break;
        case sf::Keyboard::Enter:
        case sf::Keyboard::Space: memory.flip(static_cast<std::size_t>(cursor)); break;
        default: break;
    }
}

std::string MemoryScreen::statLine() const {
    return "Toutes les paires en " + std::to_string(memory.getMoves()) + " coups";
}

void MemoryScreen::drawGame(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    draw::text(target, assets, FontId::Text,
               "Coups : " + std::to_string(memory.getMoves()) + "      (" + std::to_string(cfg::MemoryWinMoves) +
                   " ou moins : victoire)",
               30, draw::col::Ink, 480.f, 108.f, Align::Center);

    const auto& cards = memory.getCards();
    for (std::size_t i = 0; i < cards.size(); ++i) {
        const MemoryCard& card = cards[i];
        const sf::FloatRect r = cardRect(static_cast<int>(i));
        if (card.faceUp || card.matched) {
            draw::panel(target, r, card.matched ? sf::Color(225, 248, 225) : draw::col::Cream,
                        card.matched ? draw::col::Good : draw::col::Border, 4.f);
            draw::icon(target, assets.texture(Symbols[card.symbol % 6]), r.left + 16.f, r.top + 16.f, 4.f);
        } else {
            draw::panel(target, r, sf::Color(150, 120, 220), draw::col::Ink, 4.f);
            draw::text(target, assets, FontId::Title, "?", 28, sf::Color(240, 232, 255), r.left + r.width / 2.f,
                       r.top + 34.f, Align::Center);
        }
        if (keyboardUsed && static_cast<int>(i) == cursor) {   // curseur clavier : cadre doré
            sf::RectangleShape frame({r.width + 8.f, r.height + 8.f});
            frame.setPosition(r.left - 4.f, r.top - 4.f);
            frame.setFillColor(sf::Color::Transparent);
            frame.setOutlineThickness(4.f);
            frame.setOutlineColor(draw::col::Gold);
            target.draw(frame);
        }
    }
    draw::text(target, assets, FontId::Text, "Clique sur 2 cartes.      Échap : abandonner", 24,
               draw::col::Muted, 480.f, 486.f, Align::Center);
}
