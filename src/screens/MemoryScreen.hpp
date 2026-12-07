// MemoryScreen : le memory à l'écran (4 x 3 cartes, clic ou flèches + Entrée).
#pragma once

#include "model/MemoryGame.hpp"
#include "screens/MiniGameScreen.hpp"

class MemoryScreen : public MiniGameScreen {
public:
    explicit MemoryScreen(Context& ctx);

protected:
    MiniGame& miniGame() override { return memory; }
    void handleGameEvent(const sf::Event& event) override;
    void drawGame(sf::RenderTarget& target) override;
    std::string statLine() const override;

private:
    static sf::FloatRect cardRect(int index);

    MemoryGame memory;
    int cursor = 0;            // carte choisie au clavier
    bool keyboardUsed = false;
};
