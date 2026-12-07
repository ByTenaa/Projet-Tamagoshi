#include "screens/PlayScreen.hpp"

#include <algorithm>
#include <memory>

#include "screens/Context.hpp"
#include "screens/MenuScreen.hpp"
#include "screens/ShopScreen.hpp"
#include "view/Draw.hpp"

PlayScreen::PlayScreen(Context& ctx) : Screen(ctx), ui(ctx.assets), view(ctx.assets) {}

void PlayScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved) {
        ui.hover({float(event.mouseMove.x), float(event.mouseMove.y)});
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        onClick({float(event.mouseButton.x), float(event.mouseButton.y)});
    } else if (event.type == sf::Event::KeyPressed) {
        onKey(event.key);
    }
}

void PlayScreen::onKey(const sf::Event::KeyEvent& key) {
    DemoMode& demo = ctx.demo;
    if (key.code == sf::Keyboard::F1 || key.code == sf::Keyboard::Tab) {
        demo.toggle(ctx.session);
        ui.showMessage(demo.isActive() ? "Mode démo activé" : "Mode démo désactivé : vitesse x1", 2.f);
        return;
    }
    if (demo.isActive() && onDemoKey(key)) return;
    switch (key.code) {
        case sf::Keyboard::S: doAction(UIButton::Shop); break;
        case sf::Keyboard::N: doAction(UIButton::Feed); break;
        case sf::Keyboard::L: doAction(UIButton::Clean); break;
        case sf::Keyboard::J: doAction(UIButton::Play); break;
        case sf::Keyboard::Escape: doAction(UIButton::Menu); break;
        default: break;
    }
}

bool PlayScreen::onDemoKey(const sf::Event::KeyEvent& key) {
    DemoMode& demo = ctx.demo;
    GameSession& session = ctx.session;
    const float sign = key.shift ? -1.f : 1.f;   // Maj : on retire au lieu d'ajouter
    switch (key.code) {
        case sf::Keyboard::T: demo.speedUp(session); break;
        case sf::Keyboard::Left: demo.shiftTime(session, -cfg::DemoSmallTimeStep); break;
        case sf::Keyboard::Right: demo.shiftTime(session, cfg::DemoSmallTimeStep); break;
        case sf::Keyboard::Down: demo.shiftTime(session, -cfg::DemoBigTimeStep); break;
        case sf::Keyboard::Up: demo.shiftTime(session, cfg::DemoBigTimeStep); break;
        case sf::Keyboard::F: demo.changeNeed(session, NeedKind::Hunger, sign * cfg::DemoNeedStep); break;
        case sf::Keyboard::P: demo.changeNeed(session, NeedKind::Cleanliness, sign * cfg::DemoNeedStep); break;
        case sf::Keyboard::B: demo.changeNeed(session, NeedKind::Happiness, sign * cfg::DemoNeedStep); break;
        case sf::Keyboard::I: demo.setAllNeeds(session, cfg::DemoHighNeeds); break;
        case sf::Keyboard::M: demo.setAllNeeds(session, cfg::DemoMidNeeds); break;
        case sf::Keyboard::C: demo.setAllNeeds(session, cfg::DemoLowNeeds); break;
        case sf::Keyboard::E: demo.forceEvolution(session); break;
        case sf::Keyboard::G: demo.addCoins(session, key.shift ? -cfg::DemoCoinsStep : cfg::DemoCoinsStep); break;
        case sf::Keyboard::R:
            demo.reset(session);
            ui.showMessage(species::capitalized(session.getCreature().getSpecies().name) +
                               species::agree(session.getCreature().getSpecies(), " remis", " remise") +
                               " à zéro (pièces gardées)",
                           2.f);
            break;
        default: return false;
    }
    return true;
}

void PlayScreen::onClick(sf::Vector2f point) {
    if (auto button = ui.buttonAt(point)) return doAction(*button);
    if (!view.contains(point)) return;

    // Un clic sur la créature : câlin... ou morsure si elle a faim
    const Species& kind = ctx.session.getCreature().getSpecies();
    switch (ctx.session.poke()) {
        case PokeResult::Bite:
            view.bite(point.x);
            ui.showMessage("Aïe ! " + species::capitalized(species::pronoun(kind)) + " a faim et " +
                           species::pronoun(kind) + " mord ! (Bonheur -" +
                           std::to_string(static_cast<int>(cfg::BitePenalty)) + ")");
            break;
        case PokeResult::Hug:
            view.react("play");
            ui.burst(Particle::Kind::Heart, 3, view.feet());
            break;
        case PokeResult::Ignored: break;
    }
}

void PlayScreen::doAction(UIButton button) {
    GameSession& session = ctx.session;
    switch (button) {
        case UIButton::Shop: ctx.screens.push(std::make_unique<ShopScreen>(ctx)); break;
        case UIButton::Menu: ctx.screens.push(MenuScreen::pauseMenu(ctx)); break;
        case UIButton::Play: ctx.screens.push(MenuScreen::chooseMiniGame(ctx)); break;
        case UIButton::Clean:
            session.clean();
            view.react("clean");
            ui.burst(Particle::Kind::Bubble, 10, view.feet());
            break;
        case UIButton::Feed:
            if (session.feed()) {
                view.react("eat");
                ui.burst(Particle::Kind::Apple, 4, view.feet());
            } else {
                ui.showMessage("Pas assez de pièces ! Un repas coûte " + std::to_string(cfg::FeedCost) +
                               " pièces : gagne-en avec Jouer.");
            }
            break;
    }
}

void PlayScreen::update(float realDt) {
    GameSession& session = ctx.session;
    for (const GameEvent& event : session.takeEvents()) onEvent(event);
    if (std::string notice = ctx.takeNotice(); !notice.empty()) ui.showMessage(notice);

    if (ctx.demo.isActive()) view.setWanderRange(30.f, 120.f);   // à droite du panneau démo
    else view.setWanderRange(-90.f, 90.f);
    view.update(realDt, session.getCreature(), !session.hasPet());
    ui.update(realDt);
}

void PlayScreen::onEvent(const GameEvent& event) {
    const Creature& creature = ctx.session.getCreature();
    switch (event.type) {
        case GameEvent::Type::Evolved:
            view.flash();
            ui.burst(Particle::Kind::Coin, std::clamp(event.coins / 3 + 1, 1, 8), view.feet());
            ui.showMessage("Évolution ! " + draw::stageName(creature.getStage()) + " (forme " +
                           draw::formName(creature.getForm()) + ")  +" + std::to_string(event.coins) + " pièces", 4.f);
            ctx.save();
            break;
        case GameEvent::Type::BecameAggressive:
            ui.showMessage(species::capitalized(species::pronoun(creature.getSpecies())) + " a faim... et " +
                           species::pronoun(creature.getSpecies()) + " devient " +
                           species::agree(creature.getSpecies(), "agressif !", "agressive !"));
            break;
        case GameEvent::Type::Died:
            ctx.save();
            ctx.screens.popAbove(*this);   // la mort interrompt un mini-jeu en cours
            ctx.screens.push(MenuScreen::gameOver(ctx));
            break;
    }
}

void PlayScreen::draw(sf::RenderTarget& target) {
    ui.draw(target, ctx.session, view, ctx.demo);
}
