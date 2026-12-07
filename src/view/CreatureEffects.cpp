#include "view/CreatureEffects.hpp"

#include <algorithm>
#include <cmath>

#include "view/Draw.hpp"

namespace effects {

namespace {
constexpr float Pi = 3.14159265f;

bool isBad(CreatureState s) {
    return s == CreatureState::Hungry || s == CreatureState::Dirty || s == CreatureState::Sad ||
           s == CreatureState::Sick || s == CreatureState::Dying;
}
}  // namespace

void evolutionRings(sf::RenderTarget& target, sf::Vector2f body, float progress) {
    for (int k = 0; k < 3; ++k) {
        const float tk = std::max(0.f, progress - 0.15f * static_cast<float>(k));
        sf::CircleShape ring(40.f + tk * 260.f);
        ring.setOrigin(ring.getRadius(), ring.getRadius());
        ring.setPosition(body.x, body.y - 120.f);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(8.f * (1.f - tk));
        ring.setOutlineColor(sf::Color(255, 240, 150, static_cast<sf::Uint8>(255 * (1.f - tk))));
        target.draw(ring);
    }
}

void angerAura(sf::RenderTarget& target, sf::Vector2f body, float headY, float time) {
    const float pulse = 0.5f + 0.5f * std::sin(time * 7.f);
    sf::CircleShape aura(120.f);
    aura.setOrigin(120.f, 120.f);
    aura.setScale(1.f, 0.3f);
    aura.setPosition(body.x, body.y - 4.f);
    aura.setFillColor(sf::Color(230, 40, 40, static_cast<sf::Uint8>(50 + 70 * pulse)));
    target.draw(aura);
    for (int i = 0; i < 3; ++i) {   // un peu de fumée qui monte de la tête
        const float life = std::fmod(time * 0.8f + static_cast<float>(i) / 3.f, 1.f);
        sf::CircleShape puff(10.f + 14.f * life);
        puff.setOrigin(puff.getRadius(), puff.getRadius());
        puff.setPosition(body.x + (static_cast<float>(i) - 1.f) * 40.f, headY - 60.f * life);
        puff.setFillColor(sf::Color(90, 80, 90, static_cast<sf::Uint8>(110 * (1.f - life))));
        target.draw(puff);
    }
}

void fangs(sf::RenderTarget& target, sf::Vector2f body) {
    for (float side : {-1.f, 1.f}) {
        sf::ConvexShape fang(3);
        const float fx = body.x + side * 14.f;
        const float fy = body.y - 70.f;
        fang.setPoint(0, {fx - 6.f, fy});
        fang.setPoint(1, {fx + 6.f, fy});
        fang.setPoint(2, {fx, fy + 16.f});
        fang.setFillColor(sf::Color::White);
        fang.setOutlineThickness(2.f);
        fang.setOutlineColor(draw::col::Ink);
        target.draw(fang);
    }
}

void growl(sf::RenderTarget& target, Assets& assets, sf::Vector2f body, float headY, float time) {
    // « GRRR ! » dans une étoile rouge qui tremble
    const float hx = body.x + 118.f;
    const float hy = headY + 6.f + std::sin(time * 45.f) * 2.5f;
    sf::ConvexShape burst(20);
    for (std::size_t i = 0; i < 20; ++i) {
        const float angle = 2.f * Pi * static_cast<float>(i) / 20.f;
        const float r = i % 2 == 0 ? 54.f : 38.f;
        burst.setPoint(i, {hx + r * std::cos(angle), hy + r * 0.78f * std::sin(angle)});
    }
    burst.setFillColor(sf::Color(224, 48, 48));
    burst.setOutlineThickness(3.f);
    burst.setOutlineColor(sf::Color(255, 248, 225));
    target.draw(burst);
    draw::text(target, assets, FontId::Title, "GRRR !", 12, sf::Color::White, hx, hy - 7.f, draw::Align::Center);
}

void thoughtBubble(sf::RenderTarget& target, Assets& assets, float x, float headY, float time, CreatureState state) {
    const float cy = headY - 52.f + std::sin(time * 3.f) * 3.f;
    sf::ConvexShape tail(3);
    tail.setPoint(0, {x - 8.f, cy + 30.f});
    tail.setPoint(1, {x + 8.f, cy + 30.f});
    tail.setPoint(2, {x, cy + 42.f});
    tail.setFillColor(draw::col::Cream);
    target.draw(tail);
    draw::panel(target, {x - 32.f, cy - 32.f, 64.f, 64.f}, draw::col::Cream,
                isBad(state) ? draw::col::Bad : draw::col::Border, 4.f, false);
    draw::icon(target, assets.texture(stateIcon(state)), x - 24.f, cy - 24.f, 3.f);
}

const char* stateIcon(CreatureState state) {
    switch (state) {
        case CreatureState::Full: return "ui/state_full.png";
        case CreatureState::Clean: return "ui/state_clean.png";
        case CreatureState::Happy: return "ui/state_happy.png";
        case CreatureState::Hungry: return "ui/state_hungry.png";
        case CreatureState::Dirty: return "ui/state_dirty.png";
        case CreatureState::Sad: return "ui/state_sad.png";
        case CreatureState::Thriving: return "ui/state_thriving.png";
        case CreatureState::Sick: return "ui/state_sick.png";
        case CreatureState::Dying: break;
    }
    return "ui/state_dying.png";
}

}  // namespace effects
