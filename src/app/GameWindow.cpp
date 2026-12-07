#include "app/GameWindow.hpp"

#include <algorithm>
#include <iostream>

#include "Config.hpp"

GameWindow::GameWindow(Assets& assets) : assets(assets) {
    create();
}

bool GameWindow::prepare(sf::Event& event) {
    switch (event.type) {
        case sf::Event::Resized: updateView(); return false;
        case sf::Event::KeyPressed:
            if (event.key.code != sf::Keyboard::F11) return true;
            fullscreen = !fullscreen;
            create();
            return false;
        case sf::Event::MouseMoved: {
            const sf::Vector2i p = toLogical(event.mouseMove.x, event.mouseMove.y);
            event.mouseMove.x = p.x;
            event.mouseMove.y = p.y;
            return true;
        }
        case sf::Event::MouseButtonPressed:
        case sf::Event::MouseButtonReleased: {
            const sf::Vector2i p = toLogical(event.mouseButton.x, event.mouseButton.y);
            event.mouseButton.x = p.x;
            event.mouseButton.y = p.y;
            return true;
        }
        default: return true;
    }
}

sf::RenderTarget& GameWindow::beginFrame() {
    window.clear(sf::Color::Black);
    window.setView(view);
    return window;
}

void GameWindow::capture(const std::string& file) {
    sf::Texture texture;
    if (!texture.create(window.getSize().x, window.getSize().y)) return;
    texture.update(window);
    if (!texture.copyToImage().saveToFile(file)) std::cerr << "Capture impossible : " << file << '\n';
}

void GameWindow::create() {
    if (fullscreen) {
        const auto& modes = sf::VideoMode::getFullscreenModes();
        if (!modes.empty()) window.create(modes.front(), cfg::WindowTitle, sf::Style::Fullscreen);
        else fullscreen = false;   // pas de mode plein écran : on reste en fenêtre
    }
    if (!fullscreen)
        window.create(sf::VideoMode(cfg::WindowWidth, cfg::WindowHeight), cfg::WindowTitle,
                      sf::Style::Titlebar | sf::Style::Close);
    window.setVerticalSyncEnabled(true);
    window.setKeyRepeatEnabled(false);
    const sf::Texture& icon = assets.texture("ui/icon.png");
    if (icon.getSize().x > 0) {
        const sf::Image image = icon.copyToImage();
        window.setIcon(image.getSize().x, image.getSize().y, image.getPixelsPtr());
    }
    updateView();
}

void GameWindow::updateView() {
    // L'image garde ses proportions : bandes noires sur les côtés ou en haut et en bas
    const float logicalW = static_cast<float>(cfg::WindowWidth);
    const float logicalH = static_cast<float>(cfg::WindowHeight);
    const sf::Vector2u size = window.getSize();
    const float scale = std::min(static_cast<float>(size.x) / logicalW, static_cast<float>(size.y) / logicalH);
    const float w = logicalW * scale / static_cast<float>(size.x);
    const float h = logicalH * scale / static_cast<float>(size.y);
    view.reset({0.f, 0.f, logicalW, logicalH});
    view.setViewport({(1.f - w) / 2.f, (1.f - h) / 2.f, w, h});
}

sf::Vector2i GameWindow::toLogical(int x, int y) const {
    const sf::Vector2f p = window.mapPixelToCoords({x, y}, view);
    return {static_cast<int>(p.x), static_cast<int>(p.y)};
}
