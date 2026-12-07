// UI : l'interface de la partie (jauges, panneaux, pièces, 5 boutons, bandeau de message, particules, panneau démo).
#pragma once

#include <SFML/Graphics.hpp>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "model/DemoMode.hpp"
#include "model/GameSession.hpp"
#include "view/Assets.hpp"
#include "view/Button.hpp"
#include "view/CreatureView.hpp"
#include "view/NeedBar.hpp"

enum class UIButton { Shop, Feed, Clean, Play, Menu };   // même ordre que les boutons à l'écran

struct Particle {
    enum class Kind { Apple, Bubble, Heart, Coin };
    Kind kind;
    sf::Vector2f position;
    sf::Vector2f velocity;
    float life;
    float maxLife;
};

class UI {
public:
    explicit UI(Assets& assets);

    std::optional<UIButton> buttonAt(sf::Vector2f point) const;
    void hover(sf::Vector2f point);
    void showMessage(const std::string& utf8, float duration = cfg::MessageDuration);
    void burst(Particle::Kind kind, int count, sf::Vector2f around);
    void update(float dt);

    // Toute la partie : décor, panneaux, créature, boutons, particules, (panneau démo), message
    void draw(sf::RenderTarget& target, const GameSession& session, const CreatureView& view,
              const DemoMode& demo);

private:
    void drawBars(sf::RenderTarget& target, const Creature& creature);
    void drawInfo(sf::RenderTarget& target, const GameSession& session);
    void drawStates(sf::RenderTarget& target, const Creature& creature);
    void drawCoins(sf::RenderTarget& target, int coins);
    void drawParticles(sf::RenderTarget& target);
    void drawDemoPanel(sf::RenderTarget& target, const GameSession& session);
    void drawMessage(sf::RenderTarget& target, bool demo);

    Assets& assets;
    std::vector<NeedBar> bars;
    std::vector<Button> buttons;
    std::vector<Particle> particles;
    std::mt19937 rng;
    std::string message;
    float messageTimer = 0.f;
    float time = 0.f;
};
