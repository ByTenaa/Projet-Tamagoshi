#include "demo/DemoMode.hpp"

#include <algorithm>
#include <cmath>

void DemoMode::speedUp(GameClock& clock) {
    // On repère la vitesse actuelle dans le tableau, puis on prend la suivante (en boucle).
    std::size_t index = 0;
    for (std::size_t i = 0; i < cfg::DemoTimeScales.size(); ++i) {
        if (std::fabs(cfg::DemoTimeScales[i] - clock.getTimeScale()) < 0.01f) index = i;
    }
    clock.setTimeScale(cfg::DemoTimeScales[(index + 1) % cfg::DemoTimeScales.size()]);
}

void DemoMode::setGameTime(GameClock& clock, float t) { clock.setGameTime(t); }

void DemoMode::setNeed(Creature& creature, NeedKind need, float value) {
    creature.getNeed(need).setValue(value);
}

void DemoMode::triggerEvolution(EvolutionManager& manager, Creature& creature) {
    manager.forceEvolution(creature);
}

void DemoMode::resetScenario(Creature& creature, GameClock& clock) {
    creature = Creature(creature.getName());   // mêmes nom, mais besoins, âge, stade et forme repartent de zéro
    clock.setGameTime(0.f);
    clock.setTimeScale(1.f);
}

void DemoMode::shiftTime(GameClock& clock, Creature& creature, float delta) {
    const float t = std::max(0.f, clock.getGameTime() + delta);
    setGameTime(clock, t);
    creature.setAge(t);                        // l'âge suit le temps de jeu, même quand on le règle à la main
}

void DemoMode::adjustNeed(Creature& creature, NeedKind need, float delta) {
    setNeed(creature, need, creature.getNeed(need).getValue() + delta);
}

void DemoMode::handleEvent(const sf::Event& event, GameClock& clock, Creature& creature, EvolutionManager& manager) {
    if (event.type != sf::Event::KeyPressed) return;
    const sf::Keyboard::Key key = event.key.code;

    if (key == sf::Keyboard::F1 || key == sf::Keyboard::Tab) {
        toggle();
        if (!active) clock.setTimeScale(1.f);  // en quittant la démo, le jeu retrouve son rythme normal
        return;
    }
    if (!active) return;

    const float sign = event.key.shift ? -1.f : 1.f;   // Maj + lettre : on diminue au lieu d'augmenter
    switch (key) {
        case sf::Keyboard::T: speedUp(clock); break;
        case sf::Keyboard::Right: shiftTime(clock, creature, +cfg::DemoSmallTimeStep); break;
        case sf::Keyboard::Left: shiftTime(clock, creature, -cfg::DemoSmallTimeStep); break;
        case sf::Keyboard::Up: shiftTime(clock, creature, +cfg::DemoBigTimeStep); break;
        case sf::Keyboard::Down: shiftTime(clock, creature, -cfg::DemoBigTimeStep); break;

        case sf::Keyboard::F: adjustNeed(creature, NeedKind::Hunger, sign * cfg::DemoNeedStep); break;
        case sf::Keyboard::P: adjustNeed(creature, NeedKind::Cleanliness, sign * cfg::DemoNeedStep); break;
        case sf::Keyboard::B: adjustNeed(creature, NeedKind::Happiness, sign * cfg::DemoNeedStep); break;

        // Situations de test prêtes à l'emploi : Idéal / Moyen / Critique
        case sf::Keyboard::I:
        case sf::Keyboard::M:
        case sf::Keyboard::C: {
            const float v = (key == sf::Keyboard::I) ? 100.f : (key == sf::Keyboard::M) ? 50.f : 10.f;
            for (NeedKind k : {NeedKind::Hunger, NeedKind::Cleanliness, NeedKind::Happiness}) setNeed(creature, k, v);
            break;
        }

        case sf::Keyboard::E: triggerEvolution(manager, creature); break;
        case sf::Keyboard::R:
            resetScenario(creature, clock);
            manager.reset();
            break;
        default: break;
    }
}

void DemoMode::handleEvent(const sf::Event& event, GameClock& clock, Creature& creature, EvolutionManager& manager,
                           Wallet& wallet) {
    if (active && event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::G) {
        if (event.key.shift) wallet.setCoins(wallet.getCoins() - cfg::DemoCoinsStep);
        else wallet.add(cfg::DemoCoinsStep);
        return;
    }
    handleEvent(event, clock, creature, manager);
}
