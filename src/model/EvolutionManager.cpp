#include "model/EvolutionManager.hpp"

#include <algorithm>
#include <utility>

EvolutionManager::EvolutionManager(std::vector<float> deadlines) : deadlines(std::move(deadlines)) {}

bool EvolutionManager::update(Creature& creature, float gameTime) const {
    const std::optional<float> deadline = nextDeadline(creature);
    if (!deadline || gameTime < *deadline) return false;
    return force(creature);
}

bool EvolutionManager::force(Creature& creature) const {
    if (!nextDeadline(creature)) return false;
    const auto next = static_cast<EvolutionStage>(static_cast<int>(creature.getStage()) + 1);
    creature.evolveTo(next, chooseForm(creature));
    return true;
}

std::optional<float> EvolutionManager::timeUntilNext(const Creature& creature, float gameTime) const {
    const std::optional<float> deadline = nextDeadline(creature);
    if (!deadline) return std::nullopt;
    return std::max(0.f, *deadline - gameTime);
}

EvolutionForm EvolutionManager::chooseForm(const Creature& creature) {
    const float score = (creature.getNeed(NeedKind::Hunger) + creature.getNeed(NeedKind::Cleanliness) +
                         creature.getNeed(NeedKind::Happiness)) / 3.f;
    if (score >= cfg::FavorableScore) return EvolutionForm::Favorable;
    if (score < cfg::UnfavorableScore) return EvolutionForm::Unfavorable;
    return EvolutionForm::Neutral;
}

std::optional<float> EvolutionManager::nextDeadline(const Creature& creature) const {
    const auto index = static_cast<std::size_t>(creature.getStage());
    if (index >= deadlines.size() || creature.getStage() == EvolutionStage::Adult) return std::nullopt;
    return deadlines[index];
}
