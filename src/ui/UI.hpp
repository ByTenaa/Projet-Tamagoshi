// L'interface complète : décor, jauges, boutons, panneau d'états, créature animée,
// messages... C'est le seul endroit (avec le mini-jeu) qui DESSINE. (énoncé §3, diagramme 08)
#pragma once

#include <SFML/Graphics.hpp>
#include <random>
#include <string>
#include <vector>

#include "actions/ActionController.hpp"
#include "model/Creature.hpp"
#include "shop/Inventory.hpp"
#include "ui/Button.hpp"
#include "ui/CreatureView.hpp"
#include "ui/NeedBar.hpp"

class DemoMode;
class GameClock;
class EvolutionManager;

// Ce que le joueur a demandé via l'interface (clic ou raccourci clavier).
enum class UIAction { None, Feed, Clean, Play, OpenShop, OpenMenu, Poke };

// Où la créature se promène selon l'écran (les panneaux ne doivent pas la cacher).
enum class SceneLayout { Normal, Demo, Menu, Shop };

// Ce que l'interface affiche en plus de la créature : pièces, boosts en cours, décor et accessoires portés.
struct HudData {
    int coins = 0;
    float slowLeft = 0.f;                 // potion de lenteur : secondes de jeu restantes
    float luckyLeft = 0.f;                // trèfle : secondes de jeu restantes
    std::string theme = "meadow";         // décor affiché
    Equipped equipped;                    // accessoires portés par la créature
};

class UI {
public:
    UI();

    // Traduit un événement (clic, survol, raccourci clavier) en action demandée.
    UIAction handleEvent(const sf::Event& event);
    // dt en secondes RÉELLES : les animations ne s'accélèrent pas avec le mode démo.
    void update(float dt, const Creature& creature);
    void draw(sf::RenderTarget& window, const Creature& creature);

    // --- retours visuels demandés par Game ----------------------------------------
    void onAction(UIAction action);                       // petites icônes + réaction de la créature
    void onEvolution(const Creature& creature, int coinsWon);   // flash + message "Évolution !" + pièces offertes
    void showMessage(const std::string& utf8, float duration = 3.f);
    void setNextEvolution(float secondsLeft);             // < 0 : plus d'évolution à venir
    void setActionsEnabled(bool enabled);                 // boutons grisés pendant un mini-jeu
    void setLayout(SceneLayout layout);                   // la créature s'écarte du panneau de démo, du menu...
    void setHud(const HudData& data);                     // pièces, boosts, décor, accessoires
    sf::Vector2f getLastClick() const { return lastClick; }   // où on a cliqué (valable après UIAction::Poke)
    void onPoke(PokeResult result, sf::Vector2f clickPos);    // câlin ou morsure
    void onCoins(int amount);                             // pièces gagnées : elles jaillissent de la créature
    bool isCreatureAggressive() const { return view.isAggressive(); }
    void drawMessage(sf::RenderTarget& window);           // bandeau de message (dessiné en dernier par Game)
    // Décor + créature + particules, sans aucun panneau (menu principal, boutique...).
    void drawScene(sf::RenderTarget& window);

    // --- écrans annexes ----------------------------------------------------------------
    void drawNameScreen(sf::RenderTarget& window, const Creature& creature, const std::string& nameUtf8);
    void drawGameOverScreen(sf::RenderTarget& window, const Creature& creature);
    void drawDemoPanel(sf::RenderTarget& window, const DemoMode& demo, const GameClock& clock,
                       const EvolutionManager& evolution, const Creature& creature);

private:
    struct Particle {
        enum class Kind { Apple, Bubble, Heart, Coin } kind;
        sf::Vector2f position;
        sf::Vector2f velocity;
        float life;
        float maxLife;
    };

    void drawBackground(sf::RenderTarget& window);
    void drawBarsPanel(sf::RenderTarget& window, const Creature& creature);
    void drawInfoPanel(sf::RenderTarget& window, const Creature& creature);
    void drawStatesPanel(sf::RenderTarget& window, const Creature& creature);
    void drawHudExtras(sf::RenderTarget& window);        // compteur de pièces et boosts en cours
    void drawParticles(sf::RenderTarget& window);
    void spawnParticles(Particle::Kind kind, int count);

    std::vector<Button> buttons;   // Nourrir, Nettoyer, Jouer, Boutique, Menu (dans cet ordre)
    std::vector<NeedBar> bars;     // Faim, Propreté, Bonheur (dans cet ordre)
    CreatureView view;

    std::vector<Particle> particles;
    std::mt19937 rng;
    std::string message;
    float messageTimer = 0.f;
    float nextEvolutionIn = -1.f;
    bool actionsEnabled = true;
    float time = 0.f;
    HudData hud;
    SceneLayout layout = SceneLayout::Normal;
    sf::Vector2f lastClick;
};
