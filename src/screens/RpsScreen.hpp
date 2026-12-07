// RpsScreen : le chifoumi à l'écran (3 cartes à cliquer ou touches P, F, C ; les deux mains montrées 1,5 s).
#pragma once

#include "model/RockPaperScissors.hpp"
#include "screens/MiniGameScreen.hpp"

class RpsScreen : public MiniGameScreen {
public:
    explicit RpsScreen(Context& ctx);

protected:
    MiniGame& miniGame() override { return rps; }
    void handleGameEvent(const sf::Event& event) override;
    void drawGame(sf::RenderTarget& target) override;
    std::string statLine() const override;

private:
    static sf::FloatRect choiceRect(int index);
    std::string petName() const;
    void drawReveal(sf::RenderTarget& target);

    RockPaperScissors rps;
    int hovered = -1;
};
