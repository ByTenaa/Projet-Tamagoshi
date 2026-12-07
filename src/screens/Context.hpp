// Context : tout ce qu'un écran a le droit d'utiliser (la partie, les images, la pile d'écrans, la sauvegarde).
#pragma once

#include <string>
#include <utility>

#include "model/DemoMode.hpp"
#include "model/GameSession.hpp"
#include "save/SaveManager.hpp"
#include "screens/ScreenStack.hpp"
#include "view/Assets.hpp"

// Game le crée une fois et le donne à chaque écran : un écran ne connaît ni la fenêtre ni la boucle de jeu.
class Context {
public:
    Context(Assets& assets, GameSession& session, DemoMode& demo, ScreenStack& screens, const SaveManager& saves)
        : assets(assets), session(session), demo(demo), screens(screens), saves(saves) {}

    Assets& assets;          // polices et images
    GameSession& session;    // la partie : toutes les règles du jeu passent par elle
    DemoMode& demo;          // les commandes du mode démo
    ScreenStack& screens;    // ouvrir et fermer des écrans : ctx.screens.push(...), ctx.screens.pop()

    void save();   // écrit la partie sur le disque
    void quit() { quitRequested = true; }
    bool wantsToQuit() const { return quitRequested; }

    // Un message pour l'écran de partie, affiché à sa prochaine image (fin de mini-jeu, nouvelle créature...)
    void notify(std::string message) { notice = std::move(message); }
    std::string takeNotice() { return std::exchange(notice, std::string()); }

private:
    const SaveManager& saves;
    std::string notice;
    bool quitRequested = false;
};
