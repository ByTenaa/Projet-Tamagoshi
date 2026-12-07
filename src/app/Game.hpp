// Game : crée la partie, la fenêtre et la pile d'écrans, puis fait tourner la boucle évènements -> mise à jour -> dessin.
#pragma once

#include <string>
#include <vector>

#include "app/GameWindow.hpp"
#include "app/Scenario.hpp"
#include "model/DemoMode.hpp"
#include "model/GameSession.hpp"
#include "save/SaveManager.hpp"
#include "screens/Context.hpp"
#include "screens/ScreenStack.hpp"
#include "view/Assets.hpp"

class Game {
public:
    Game(Assets& assets, SaveManager saves, Scenario scenario = {});
    void run();   // jusqu'à la fermeture de la fenêtre

private:
    void handleEvents();
    void handle(sf::Event event);
    void update(float realDt);
    void render();

    // L'ordre compte : chaque membre est construit avant ceux qui en ont besoin
    SaveManager saves;
    Scenario scenario;   // scénario de test (vide en jeu normal)
    GameSession session;
    DemoMode demo;
    GameWindow window;
    ScreenStack screens;
    Context context;     // ce que les écrans reçoivent
    std::vector<std::string> pendingCaptures;
    float autosaveTimer = 0.f;
};
