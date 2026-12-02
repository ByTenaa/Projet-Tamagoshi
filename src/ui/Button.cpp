#include "ui/Button.hpp"

#include <utility>
#include <algorithm>

#include "ui/DrawUtils.hpp"

Button::Button(std::string label, std::string iconFile, std::string keyHint, sf::FloatRect bounds, sf::Color color)
    : label(std::move(label)), iconFile(std::move(iconFile)), keyHint(std::move(keyHint)), bounds(bounds), color(color) {}

void Button::draw(sf::RenderTarget& window) const {
    sf::Color fill = color;
    if (!enabled) fill = sf::Color(170, 170, 180);
    else if (hovered) fill = sf::Color(std::min(255, color.r + 30), std::min(255, color.g + 30), std::min(255, color.b + 30));

    sf::FloatRect r = bounds;
    if (hovered && enabled) r.top -= 3.f;   // petit "soulèvement" au survol
    draw::panel(window, r, fill, enabled ? draw::col::Ink : sf::Color(110, 110, 120), 4.f);

    const float scale = 3.f;
    draw::icon(window, Resources::texture(iconFile), r.left + (r.width - 16.f * scale) / 2.f, r.top + 8.f, scale,
               enabled ? sf::Color::White : sf::Color(255, 255, 255, 120));
    draw::text(window, label, Resources::FontId::Pixel, 16, enabled ? draw::col::Ink : sf::Color(90, 90, 100),
               r.left + r.width / 2.f, r.top + r.height - 28.f, draw::Align::Center);
    draw::text(window, "[" + keyHint + "]", Resources::FontId::Text, 22, sf::Color(255, 255, 255, 220),
               r.left + 8.f, r.top + 3.f);
}
