#include "model/DemoMode.hpp"

#include <algorithm>
#include <cmath>

void DemoMode::toggle(GameSession& session) {
    active = !active;
    session.immortal = active;
    if (!active) session.clock.setScale(1.f);
}

void DemoMode::speedUp(GameSession& session) {
    const auto& scales = cfg::DemoTimeScales;
    const float current = session.clock.getScale();
    std::size_t next = 0;
    for (std::size_t i = 0; i < scales.size(); ++i)
        if (std::fabs(scales[i] - current) < 0.001f) next = (i + 1) % scales.size();
    session.clock.setScale(scales[next]);
}

void DemoMode::shiftTime(GameSession& session, float seconds) {
    session.clock.setGameTime(session.clock.getGameTime() + seconds);
}

void DemoMode::changeNeed(GameSession& session, NeedKind kind, float delta) {
    session.creature.changeNeed(kind, delta);
}

void DemoMode::setAllNeeds(GameSession& session, float value) {
    for (NeedKind kind : {NeedKind::Hunger, NeedKind::Cleanliness, NeedKind::Happiness})
        session.creature.setNeed(kind, value);
}

void DemoMode::forceEvolution(GameSession& session) {
    if (session.alive && session.evolution.force(session.creature)) session.rewardEvolution();
}

void DemoMode::reset(GameSession& session) {
    session.adoptNewPet(session.creature.getName(), session.creature.getSpecies());
}

void DemoMode::addCoins(GameSession& session, int delta) {
    session.coins = std::max(0, session.coins + delta);
}
