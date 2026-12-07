// PlayScreen : l'écran de la partie ; transforme clics et touches en actions, et montre ce qui arrive à la créature.
#pragma once

#include "model/GameEvent.hpp"
#include "screens/Screen.hpp"
#include "view/CreatureView.hpp"
#include "view/UI.hpp"

class PlayScreen : public Screen {
public:
    explicit PlayScreen(Context& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float realDt) override;
    void draw(sf::RenderTarget& target) override;
    bool letsTimeRun() const override { return true; }

private:
    void onKey(const sf::Event::KeyEvent& key);
    bool onDemoKey(const sf::Event::KeyEvent& key);   // true : touche du mode démo
    void onClick(sf::Vector2f point);
    void doAction(UIButton button);
    void onEvent(const GameEvent& event);

    UI ui;
    CreatureView view;
};
