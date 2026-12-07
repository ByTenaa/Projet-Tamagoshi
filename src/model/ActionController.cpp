#include "model/ActionController.hpp"

#include <algorithm>

void ActionController::feed(Creature& creature) const {
    creature.changeNeed(NeedKind::Hunger, cfg::FeedHungerGain);
    creature.changeNeed(NeedKind::Happiness, cfg::FeedHappinessGain);
}

void ActionController::clean(Creature& creature) const {
    creature.changeNeed(NeedKind::Cleanliness, cfg::CleanCleanlinessGain);
}

void ActionController::endPlay(Creature& creature, MiniGameResult result) const {
    float gain = cfg::PlayHappinessLose;
    if (result == MiniGameResult::Win) gain = cfg::PlayHappinessWin;
    if (result == MiniGameResult::Draw) gain = cfg::PlayHappinessDraw;
    creature.changeNeed(NeedKind::Happiness, gain);
    creature.changeNeed(NeedKind::Hunger, -cfg::PlayHungerCost);
    creature.changeNeed(NeedKind::Cleanliness, -cfg::PlayCleanlinessCost);
}

PokeResult ActionController::poke(Creature& creature) {
    if (pokeCooldown > 0.f || creature.isDead()) return PokeResult::Ignored;
    pokeCooldown = cfg::PokeCooldown;
    if (creature.isAggressive()) {
        creature.changeNeed(NeedKind::Happiness, -cfg::BitePenalty);
        return PokeResult::Bite;
    }
    return PokeResult::Hug;
}

void ActionController::update(float realDt) {
    pokeCooldown = std::max(0.f, pokeCooldown - realDt);
}
