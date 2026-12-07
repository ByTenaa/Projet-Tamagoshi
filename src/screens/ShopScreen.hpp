// ShopScreen : la boutique (une seule liste : boosts puis décors), avec l'aperçu du décor choisi.
#pragma once

#include <string>

#include "model/Shop.hpp"
#include "screens/Screen.hpp"
#include "view/CreatureView.hpp"

class ShopScreen : public Screen {
public:
    explicit ShopScreen(Context& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float realDt) override;
    void draw(sf::RenderTarget& target) override;

private:
    sf::FloatRect rowRect(std::size_t index) const;
    void buySelected();
    void say(const std::string& text, bool good);
    void drawRow(sf::RenderTarget& target, std::size_t index);
    void drawDetails(sf::RenderTarget& target);
    const ShopItem& selectedItem() const;

    std::size_t selected = 0;
    std::string message;
    bool messageGood = true;
    float messageTimer = 0.f;
    CreatureView view;
};
