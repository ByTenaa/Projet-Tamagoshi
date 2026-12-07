#include "view/Button.hpp"

#include <algorithm>
#include <utility>

#include "view/Draw.hpp"

Button::Button(std::string label, std::string iconFile, std::string key, sf::FloatRect rect, sf::Color color)
    : label(std::move(label)), iconFile(std::move(iconFile)), key(std::move(key)), rect(rect), color(color) {}

void Button::draw(sf::RenderTarget& target, Assets& assets) const {
    sf::FloatRect r = rect;
    sf::Color fill = color;
    if (hovered) {
        r.top -= 3.f;   // il se soulève
        fill = sf::Color(std::min(255, color.r + 25), std::min(255, color.g + 25), std::min(255, color.b + 25));
    }
    draw::panel(target, r, fill, draw::col::Ink, 4.f);
    const float cx = r.left + r.width / 2.f;
    draw::icon(target, assets.texture(iconFile), cx - 24.f, r.top + 8.f, 3.f);

    // Le texte rétrécit s'il est trop large
    unsigned size = 16;
    while (size > 10 && draw::textWidth(assets, FontId::Title, label, size) > r.width - 16.f) --size;
    draw::text(target, assets, FontId::Title, label, size, draw::col::Ink, cx, r.top + 60.f, draw::Align::Center);
    draw::text(target, assets, FontId::Text, "[" + key + "]", 20, sf::Color(70, 60, 110), r.left + r.width - 6.f,
               r.top + 2.f, draw::Align::Right);
}
