#include "actions/MiniGameUI.hpp"

#include "Config.hpp"
#include "ui/DrawUtils.hpp"

namespace minigame_ui {

using draw::Align;
using Font = Resources::FontId;

void frame(sf::RenderTarget& window, const sf::FloatRect& rect, const std::string& title) {
    sf::RectangleShape dim({static_cast<float>(cfg::WindowWidth), static_cast<float>(cfg::WindowHeight)});
    dim.setFillColor(draw::col::Dim);
    window.draw(dim);
    draw::panel(window, rect, draw::col::Cream, draw::col::Border, 5.f);
    draw::text(window, title, Font::Pixel, 24, draw::col::Ink, rect.left + rect.width / 2.f, rect.top + 16.f, Align::Center);
}

void resultScreen(sf::RenderTarget& window, MiniGameResult result, const std::string& statLine,
                  const std::string& flavorLine, float top) {
    std::string title;
    sf::Color c;
    switch (result) {
        case MiniGameResult::Win: title = "VICTOIRE !"; c = sf::Color(40, 150, 70); break;
        case MiniGameResult::Draw: title = "PAS MAL !"; c = sf::Color(110, 100, 150); break;
        default: title = "DÉFAITE"; c = sf::Color(190, 50, 50); break;
    }
    draw::text(window, title, Font::Text, 72, c, 480.f, top, Align::Center);
    draw::text(window, statLine, Font::Text, 34, draw::col::Ink, 480.f, top + 96.f, Align::Center);
    draw::text(window, flavorLine, Font::Text, 30, draw::col::Ink, 480.f, top + 140.f, Align::Center);
    draw::text(window, "Clique ou appuie sur Entrée pour continuer", Font::Text, 28, sf::Color(110, 100, 150), 480.f,
               top + 220.f, Align::Center);
}

void hint(sf::RenderTarget& window, const std::string& text, float y) {
    draw::text(window, text, Font::Text, 26, sf::Color(110, 100, 150), 480.f, y, Align::Center);
}

}  // namespace minigame_ui
