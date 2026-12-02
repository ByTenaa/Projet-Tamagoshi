#include "model/Creature.hpp"

#include <algorithm>
#include <utility>

#include "model/StateResolver.hpp"

Creature::Creature(std::string name)
    : name(std::move(name)),
      hunger("Faim", cfg::HungerDecayPerSecond),
      cleanliness("Propreté", cfg::CleanlinessDecayPerSecond),
      happiness("Bonheur", cfg::HappinessDecayPerSecond),
      age(0.f),
      stage(EvolutionStage::Baby),
      form(EvolutionForm::Neutral) {
    refreshStates();
}

void Creature::update(float dt, float decayFactor) {
    hunger.update(dt * decayFactor);
    cleanliness.update(dt * decayFactor);
    happiness.update(dt * decayFactor);
    age += dt;
    refreshStates();
}

void Creature::feed() {
    hunger.increase(cfg::FeedHungerGain);
    happiness.increase(cfg::FeedHappinessGain);
    refreshStates();
}

void Creature::clean() {
    cleanliness.increase(cfg::CleanCleanlinessGain);
    refreshStates();
}

void Creature::play(MiniGameResult result) {
    switch (result) {
        case MiniGameResult::Win: happiness.increase(cfg::PlayHappinessWin); break;
        case MiniGameResult::Draw: happiness.increase(cfg::PlayHappinessDraw); break;
        case MiniGameResult::Lose: happiness.increase(cfg::PlayHappinessLose); break;
    }
    hunger.decrease(cfg::PlayHungerCost);
    cleanliness.decrease(cfg::PlayCleanlinessCost);
    refreshStates();
}

bool Creature::provoke() {
    if (!hasState(CreatureState::Hungry)) return false;
    happiness.decrease(cfg::BitePenalty);
    refreshStates();
    return true;
}

void Creature::evolveTo(EvolutionStage newStage, EvolutionForm newForm) {
    stage = newStage;
    form = newForm;
}

bool Creature::hasState(CreatureState s) const {
    return std::find(states.begin(), states.end(), s) != states.end();
}

const Need& Creature::getNeed(NeedKind kind) const {
    switch (kind) {
        case NeedKind::Hunger: return hunger;
        case NeedKind::Cleanliness: return cleanliness;
        default: return happiness;
    }
}

Need& Creature::getNeed(NeedKind kind) {
    return const_cast<Need&>(static_cast<const Creature*>(this)->getNeed(kind));
}

bool Creature::isDead() const {
    return hunger.getValue() <= 0.f && cleanliness.getValue() <= 0.f && happiness.getValue() <= 0.f;
}

void Creature::refreshStates() { states = StateResolver::resolve(*this); }
