#include "ui/NeedBar.hpp"

#include <cmath>
#include <utility>

#include "ui/DrawUtils.hpp"

NeedBar::NeedBar(std::string label, std::string iconFile, sf::Vector2f position, sf::Color color)
    : label(std::move(label)), iconFile(std::move(iconFile)), position(position), color(color) {}

void NeedBar::draw(sf::RenderTarget& window, const Need& need) const {
    draw::icon(window, Resources::texture(iconFile), position.x, position.y, 2.f);
    draw::text(window, label, Resources::FontId::Text, 24, draw::col::Ink, position.x + 40.f, position.y + 4.f);

    const sf::Vector2f barPos(position.x + 128.f, position.y + 8.f);
    const sf::Vector2f barSize(130.f, 16.f);

    sf::RectangleShape back(barSize + sf::Vector2f(4.f, 4.f));
    back.setPosition(barPos - sf::Vector2f(2.f, 2.f));
    back.setFillColor(draw::col::Ink);
    window.draw(back);
    sf::RectangleShape empty(barSize);
    empty.setPosition(barPos);
    empty.setFillColor(sf::Color(200, 196, 210));
    window.draw(empty);

    // Presque vide (<= 20) : la barre devient rouge et clignote. Presque pleine (>= 80) : reflet doré.
    sf::Color fill = color;
    if (need.isAlmostEmpty()) {
        const bool on = std::fmod(blink.getElapsedTime().asSeconds(), 0.6f) < 0.35f;
        fill = on ? draw::col::Bad : sf::Color(150, 40, 40);
    }
    sf::RectangleShape bar({barSize.x * need.getRatio(), barSize.y});
    bar.setPosition(barPos);
    bar.setFillColor(fill);
    window.draw(bar);
    sf::RectangleShape shine({barSize.x * need.getRatio(), 4.f});   // reflet clair en haut de la barre
    shine.setPosition(barPos);
    shine.setFillColor(sf::Color(255, 255, 255, 70));
    window.draw(shine);
    if (need.isAlmostFull()) {
        sf::RectangleShape gold({barSize.x * need.getRatio(), 3.f});
        gold.setPosition(barPos + sf::Vector2f(0.f, barSize.y - 3.f));
        gold.setFillColor(draw::col::Gold);
        window.draw(gold);
    }

    draw::text(window, std::to_string(static_cast<int>(need.getValue())), Resources::FontId::Text, 24, draw::col::Ink,
               barPos.x + barSize.x + 38.f, position.y + 4.f, draw::Align::Right);
}
