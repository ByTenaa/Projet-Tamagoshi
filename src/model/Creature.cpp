#include "model/Creature.hpp"

#include <algorithm>
#include <utility>

#include "model/StateResolver.hpp"

Creature::Creature(std::string name, const Species& kind)
    : speciesData(&kind),
      name(std::move(name)),
      hunger(kind.hungerDecay),
      cleanliness(kind.cleanlinessDecay),
      happiness(kind.happinessDecay) {
    refreshStates();
}

void Creature::update(float gameDt) {
    hunger.decay(gameDt);
    cleanliness.decay(gameDt);
    happiness.decay(gameDt);
    refreshStates();
}

void Creature::changeNeed(NeedKind kind, float delta) {
    need(kind).change(delta);
    refreshStates();
}

void Creature::setNeed(NeedKind kind, float value) {
    need(kind).setValue(value);
    refreshStates();
}

float Creature::getNeed(NeedKind kind) const {
    return need(kind).getValue();
}

void Creature::evolveTo(EvolutionStage newStage, EvolutionForm newForm) {
    stage = newStage;
    form = newForm;
}

bool Creature::hasState(CreatureState state) const {
    return std::find(states.begin(), states.end(), state) != states.end();
}

std::optional<CreatureState> Creature::dominantState() const {
    if (hasState(CreatureState::Dying)) return CreatureState::Dying;
    if (hasState(CreatureState::Sick)) return CreatureState::Sick;

    // Parmi Affamée / Sale / Triste : celui dont le besoin est le plus bas (à égalité : cet ordre)
    const std::pair<CreatureState, NeedKind> bad[] = {
        {CreatureState::Hungry, NeedKind::Hunger},
        {CreatureState::Dirty, NeedKind::Cleanliness},
        {CreatureState::Sad, NeedKind::Happiness}};
    std::optional<CreatureState> worst;
    float worstValue = cfg::NeedMax + 1.f;
    for (const auto& [state, kind] : bad) {
        if (hasState(state) && getNeed(kind) < worstValue) {
            worst = state;
            worstValue = getNeed(kind);
        }
    }
    if (worst) return worst;

    for (CreatureState good : {CreatureState::Thriving, CreatureState::Happy, CreatureState::Full,
                               CreatureState::Clean}) {
        if (hasState(good)) return good;
    }
    return std::nullopt;
}

bool Creature::isAggressive() const {
    return hasState(CreatureState::Hungry) && !hasState(CreatureState::Sick) &&
           !hasState(CreatureState::Dying);
}

bool Creature::isDead() const {
    return hunger.getValue() <= cfg::NeedMin && cleanliness.getValue() <= cfg::NeedMin &&
           happiness.getValue() <= cfg::NeedMin;
}

Need& Creature::need(NeedKind kind) {
    switch (kind) {
        case NeedKind::Hunger: return hunger;
        case NeedKind::Cleanliness: return cleanliness;
        case NeedKind::Happiness: break;
    }
    return happiness;
}

const Need& Creature::need(NeedKind kind) const {
    switch (kind) {
        case NeedKind::Hunger: return hunger;
        case NeedKind::Cleanliness: return cleanliness;
        case NeedKind::Happiness: break;
    }
    return happiness;
}

void Creature::refreshStates() {
    states = StateResolver::resolve(hunger.getValue(), cleanliness.getValue(), happiness.getValue());
}
