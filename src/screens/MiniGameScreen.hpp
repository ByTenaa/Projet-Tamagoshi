// MiniGameScreen : ce que les mini-jeux ont en commun à l'écran (cadre, abandon avec Échap, écran de résultat).
#pragma once

#include <string>

#include "model/MiniGame.hpp"
#include "screens/Screen.hpp"

class MiniGameScreen : public Screen {
public:
    void handleEvent(const sf::Event& event) final;
    void update(float realDt) final;
    void draw(sf::RenderTarget& target) final;
    bool letsTimeRun() const override { return true; }   // la créature continue de vivre pendant qu'on joue
    bool isOverlay() const override { return true; }

protected:
    MiniGameScreen(Context& ctx, std::string title);

    virtual MiniGame& miniGame() = 0;
    virtual void handleGameEvent(const sf::Event& event) = 0;
    virtual void drawGame(sf::RenderTarget& target) = 0;
    virtual std::string statLine() const = 0;   // pour l'écran de résultat (« Score : 2 - 1 »...)

    float time = 0.f;   // temps réel depuis le début (petites animations)

private:
    void finish();   // gains crédités, retour à la partie
    void drawResult(sf::RenderTarget& target);

    std::string title;
};
