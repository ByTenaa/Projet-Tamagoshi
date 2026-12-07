// RulesScreen : les règles du jeu en 4 pages (flèches gauche / droite), avec les vraies valeurs de Config.
#pragma once

#include <string>
#include <vector>

#include "model/Species.hpp"
#include "screens/Screen.hpp"

class RulesScreen : public Screen {
public:
    explicit RulesScreen(Context& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float) override {}
    void draw(sf::RenderTarget& target) override;
    bool isOverlay() const override { return true; }

private:
    struct Page {
        std::string title;
        std::vector<std::string> paragraphs;   // « - » au début : une puce
    };
    static std::vector<Page> makePages(const Species& kind);   // textes accordés à l'espèce
    void turn(int delta);

    std::vector<Page> pages;
    int page = 0;
};
