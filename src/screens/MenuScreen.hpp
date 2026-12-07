// MenuScreen : une liste d'options (souris ou flèches + Entrée) ; sert au menu principal, à la pause, aux confirmations...
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "model/Creature.hpp"
#include "screens/Screen.hpp"
#include "view/CreatureView.hpp"

struct MenuOption {
    std::string label;
    std::function<void()> action;
    bool enabled = true;
    sf::Keyboard::Key shortcut = sf::Keyboard::Unknown;   // touche directe (ex. C pour Chifoumi)
};

class MenuScreen : public Screen {
public:
    enum class Style {
        Main,     // plein écran : décor, grand titre, créature qui se promène
        Dialog,   // fenêtre au milieu, par-dessus l'écran du dessous
        Danger    // comme Dialog, bordure rouge (game over)
    };

    MenuScreen(Context& ctx, Style style, std::string title, std::vector<std::string> lines,
               std::vector<MenuOption> options, std::size_t selected = 0, std::function<void()> onEscape = {});

    // Les menus du jeu (MenuFactories.cpp)
    static std::unique_ptr<Screen> mainMenu(Context& ctx);
    static std::unique_ptr<Screen> pauseMenu(Context& ctx);
    static std::unique_ptr<Screen> confirmNewGame(Context& ctx);
    static std::unique_ptr<Screen> chooseMiniGame(Context& ctx);
    static std::unique_ptr<Screen> gameOver(Context& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float realDt) override;
    void draw(sf::RenderTarget& target) override;
    bool isOverlay() const override { return style != Style::Main; }

private:
    sf::FloatRect optionRect(std::size_t index) const;
    sf::FloatRect dialogRect() const;
    void move(int delta);
    void activate(std::size_t index);
    void drawOptions(sf::RenderTarget& target);

    Style style;
    std::string title;
    std::vector<std::string> lines;
    std::vector<MenuOption> options;
    std::size_t selected;
    std::function<void()> onEscape;
    float time = 0.f;
    Creature hatchling;   // la créature montrée au menu principal quand il n'y en a pas d'autre
    CreatureView view;
};
