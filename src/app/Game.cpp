#include "app/Game.hpp"

#include <algorithm>
#include <utility>

#include "Config.hpp"
#include "screens/MenuScreen.hpp"

Game::Game(Assets& assets, SaveManager saves, Scenario scenario)
    : saves(std::move(saves)),
      scenario(std::move(scenario)),
      window(assets),
      context(assets, session, demo, screens, this->saves) {
    if (auto data = this->saves.load()) session.loadSaveData(*data);   // reprend là où on s'était arrêté
    screens.push(MenuScreen::mainMenu(context));
    screens.applyChanges();
}

void Game::run() {
    sf::Clock clock;
    while (window.isOpen() && !context.wantsToQuit() && !screens.isEmpty()) {
        const float realDt = std::min(clock.restart().asSeconds(), cfg::MaxFrameDt);
        scenario.advance(realDt);
        handleEvents();
        update(realDt);
        screens.applyChanges();
        if (!screens.isEmpty()) render();
    }
    context.save();
    window.close();
}

void Game::handleEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        // Pendant un scénario de test, seule la fermeture compte : la vraie souris ne doit rien changer
        if (!scenario.isActive() || event.type == sf::Event::Closed) handle(event);
        screens.applyChanges();   // la touche suivante va au nouvel écran du dessus
    }

    // Scénario de test : des évènements « tapés » par un fichier
    for (const Scenario::Step& step : scenario.takeDue()) {
        if (step.capture) pendingCaptures.push_back(step.file);
        else if (step.quit) context.quit();
        else handle(step.event);
        screens.applyChanges();
    }
}

void Game::handle(sf::Event event) {
    if (event.type == sf::Event::Closed) return context.quit();
    if (window.prepare(event)) screens.handleEvent(event);
}

void Game::update(float realDt) {
    // Le temps de jeu n'avance que si l'écran du dessus le permet (partie, mini-jeu) : menus = pause
    if (screens.timeRuns()) session.update(realDt);
    screens.update(realDt);

    autosaveTimer += realDt;
    if (autosaveTimer >= cfg::AutosaveInterval) {
        autosaveTimer = 0.f;
        context.save();
    }
}

void Game::render() {
    sf::RenderTarget& target = window.beginFrame();
    screens.draw(target);
    for (const std::string& file : pendingCaptures) window.capture(file);
    pendingCaptures.clear();
    window.endFrame();
}
