// Les menus du jeu : chacun est une MenuScreen avec ses options et ce qu'elles font.
#include <memory>

#include "screens/Context.hpp"
#include "screens/MenuScreen.hpp"
#include "screens/MiniGames.hpp"
#include "screens/NameScreen.hpp"
#include "screens/PlayScreen.hpp"
#include "screens/RulesScreen.hpp"
#include "view/Draw.hpp"

std::unique_ptr<Screen> MenuScreen::mainMenu(Context& ctx) {
    const bool canContinue = ctx.session.hasPet();
    std::vector<MenuOption> options = {
        {"Continuer", [&ctx] { ctx.screens.replaceAll(std::make_unique<PlayScreen>(ctx)); }, canContinue},
        {"Nouvelle partie",
         [&ctx] {
             // Une créature vivante serait écrasée : on demande d'abord
             if (ctx.session.hasPet()) ctx.screens.push(confirmNewGame(ctx));
             else ctx.screens.push(std::make_unique<NameScreen>(ctx, false));
         }},
        {"Règles", [&ctx] { ctx.screens.push(std::make_unique<RulesScreen>(ctx)); }},
        {"Quitter", [&ctx] { ctx.quit(); }}};
    return std::make_unique<MenuScreen>(ctx, Style::Main, "CESICHI", std::vector<std::string>{"ton animal virtuel"},
                                        std::move(options), canContinue ? 0 : 1);
}

std::unique_ptr<Screen> MenuScreen::pauseMenu(Context& ctx) {
    std::vector<MenuOption> options = {
        {"Reprendre", [&ctx] { ctx.screens.pop(); }},
        {"Règles", [&ctx] { ctx.screens.push(std::make_unique<RulesScreen>(ctx)); }},
        {"Menu principal",
         [&ctx] {
             ctx.save();
             ctx.screens.replaceAll(mainMenu(ctx));
         }},
        {"Quitter", [&ctx] { ctx.quit(); }}};
    return std::make_unique<MenuScreen>(ctx, Style::Dialog, "PAUSE",
                                        std::vector<std::string>{"Le temps est arrêté.", "La partie est sauvegardée toute seule."},
                                        std::move(options), 0, [&ctx] { ctx.screens.pop(); });
}

std::unique_ptr<Screen> MenuScreen::confirmNewGame(Context& ctx) {
    const std::string name = ctx.session.getCreature().getName();
    std::vector<MenuOption> options = {
        {"Non", [&ctx] { ctx.screens.pop(); }},
        {"Oui, recommencer",
         [&ctx] {
             ctx.screens.pop();
             ctx.screens.push(std::make_unique<NameScreen>(ctx, true));
         }}};
    return std::make_unique<MenuScreen>(
        ctx, Style::Dialog, "Écraser la partie ?",
        std::vector<std::string>{name + ", tes pièces et tes décors", "seront remplacés par une nouvelle partie."},
        std::move(options), 0, [&ctx] { ctx.screens.pop(); });
}

std::unique_ptr<Screen> MenuScreen::chooseMiniGame(Context& ctx) {
    // Une option par mini-jeu de la liste (MiniGames.cpp), puis « Retour »
    std::vector<MenuOption> options;
    for (const MiniGameEntry& game : miniGames()) {
        const auto key = static_cast<sf::Keyboard::Key>(sf::Keyboard::A + (game.key - 'A'));
        options.push_back({game.label + " [" + game.key + "]",
                           [&ctx, &game] {
                               ctx.screens.pop();
                               ctx.screens.push(game.create(ctx));
                           },
                           true, key});
    }
    options.push_back({"Retour", [&ctx] { ctx.screens.pop(); }});
    const Species& kind = ctx.session.getCreature().getSpecies();
    return std::make_unique<MenuScreen>(
        ctx, Style::Dialog, "À quoi jouer ?",
        std::vector<std::string>{std::string("Jouer ") + species::agree(kind, "le rend heureux", "la rend heureuse") +
                                     " et rapporte des pièces.",
                                 "Attention : le temps continue de passer !"},
        std::move(options), 0, [&ctx] { ctx.screens.pop(); });
}

std::unique_ptr<Screen> MenuScreen::gameOver(Context& ctx) {
    const GameSession& session = ctx.session;
    const Creature& creature = session.getCreature();
    const Species& kind = creature.getSpecies();
    std::vector<MenuOption> options = {
        {species::agree(kind, "Nouveau ", "Nouvelle ") + std::string(kind.name),
         [&ctx] { ctx.screens.push(std::make_unique<NameScreen>(ctx, false)); }},
        {"Menu principal", [&ctx] { ctx.screens.replaceAll(mainMenu(ctx)); }}};
    return std::make_unique<MenuScreen>(
        ctx, Style::Danger, "GAME OVER",
        std::vector<std::string>{creature.getName() + " n'a pas survécu...",
                                 "Stade : " + draw::stageName(creature.getStage()) + "    Âge : " +
                                     draw::clock(session.getAge()),
                                 "Tes pièces et tes décors sont gardés."},
        std::move(options), 0, [&ctx] { ctx.screens.replaceAll(mainMenu(ctx)); });
}
