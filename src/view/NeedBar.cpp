#include "view/NeedBar.hpp"

#include <cmath>
#include <utility>

#include "Config.hpp"
#include "view/Draw.hpp"

namespace {
constexpr float BarOffsetX = 128.f;
constexpr float BarWidth = 130.f;
constexpr float BarHeight = 16.f;
}  // namespace

NeedBar::NeedBar(std::string label, std::string iconFile, sf::Vector2f position, sf::Color color)
    : label(std::move(label)), iconFile(std::move(iconFile)), position(position), color(color) {}

void NeedBar::draw(sf::RenderTarget& target, Assets& assets, float value, float time) const {
    const float x = position.x;
    const float y = position.y;
    draw::icon(target, assets.texture(iconFile), x, y, 2.f);
    draw::text(target, assets, FontId::Text, label, 26, draw::col::Ink, x + 40.f, y - 2.f);

    // Fond, puis remplissage
    sf::RectangleShape back({BarWidth + 6.f, BarHeight + 6.f});
    back.setPosition(x + BarOffsetX - 3.f, y + 5.f);
    back.setFillColor(draw::col::Ink);
    target.draw(back);

    const bool almostEmpty = value <= cfg::AlmostEmptyThreshold;
    const bool blinkOn = std::fmod(time, 0.6f) < 0.3f;
    sf::RectangleShape fill({BarWidth * value / cfg::NeedMax, BarHeight});
    fill.setPosition(x + BarOffsetX, y + 8.f);
    fill.setFillColor(almostEmpty && blinkOn ? sf::Color(230, 70, 70) : color);
    target.draw(fill);

    // Presque plein : un trait doré au-dessus de la barre
    if (value >= cfg::AlmostFullThreshold) {
        sf::RectangleShape shine({BarWidth * value / cfg::NeedMax, 3.f});
        shine.setPosition(x + BarOffsetX, y + 8.f);
        shine.setFillColor(draw::col::Gold);
        target.draw(shine);
    }
    draw::text(target, assets, FontId::Text, std::to_string(static_cast<int>(std::ceil(value))), 26,
               draw::col::Ink, x + BarOffsetX + BarWidth + 50.f, y - 2.f, draw::Align::Right);
}
