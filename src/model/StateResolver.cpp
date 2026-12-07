#include "model/StateResolver.hpp"

#include "Config.hpp"

std::vector<CreatureState> StateResolver::resolve(float hunger, float cleanliness, float happiness) {
    std::vector<CreatureState> states;
    const auto full = [](float v) { return v >= cfg::AlmostFullThreshold; };
    const auto empty = [](float v) { return v <= cfg::AlmostEmptyThreshold; };

    // Un état par besoin presque plein ou presque vide
    if (full(hunger)) states.push_back(CreatureState::Full);
    if (full(cleanliness)) states.push_back(CreatureState::Clean);
    if (full(happiness)) states.push_back(CreatureState::Happy);
    if (empty(hunger)) states.push_back(CreatureState::Hungry);
    if (empty(cleanliness)) states.push_back(CreatureState::Dirty);
    if (empty(happiness)) states.push_back(CreatureState::Sad);

    // Les états combinés
    const int emptyCount = int(empty(hunger)) + int(empty(cleanliness)) + int(empty(happiness));
    if (full(hunger) && full(cleanliness) && full(happiness)) states.push_back(CreatureState::Thriving);
    if (emptyCount == 2) states.push_back(CreatureState::Sick);
    if (emptyCount == 3) states.push_back(CreatureState::Dying);
    return states;
}
