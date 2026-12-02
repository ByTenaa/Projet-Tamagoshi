#include "time/EvolutionManager.hpp"

#include <algorithm>
#include <utility>

EvolutionManager::EvolutionManager() : deadlines(cfg::EvolutionDeadlines) {}

EvolutionManager::EvolutionManager(std::vector<float> deadlines) : deadlines(std::move(deadlines)) {}

void EvolutionManager::update(Creature& creature, float gameTime) {
    if (!hasNextDeadline()) return;                    // plus d'échéance : forme finale
    if (gameTime >= getNextDeadline()) evolve(creature);
}

float EvolutionManager::computeScore(const Creature& creature) {
    return (creature.getHunger().getValue() + creature.getCleanliness().getValue() +
            creature.getHappiness().getValue()) / 3.f;
}

EvolutionForm EvolutionManager::determineForm(const Creature& creature) const {
    const float score = computeScore(creature);
    if (score >= cfg::FavorableScore) return EvolutionForm::Favorable;     // besoins élevés
    if (score < cfg::UnfavorableScore) return EvolutionForm::Unfavorable;  // besoins faibles
    return EvolutionForm::Neutral;                                         // besoins moyens
}

void EvolutionManager::forceEvolution(Creature& creature) { evolve(creature); }

void EvolutionManager::reset() { nextDeadline = 0; }

void EvolutionManager::setNextDeadlineIndex(int index) {
    nextDeadline = std::clamp(index, 0, static_cast<int>(deadlines.size()));
}

void EvolutionManager::evolve(Creature& creature) {
    EvolutionStage next;
    switch (creature.getStage()) {
        case EvolutionStage::Baby: next = EvolutionStage::Teen; break;
        case EvolutionStage::Teen: next = EvolutionStage::Adult; break;
        default: return;                               // déjà Adulte : forme finale, rien à faire
    }
    creature.evolveTo(next, determineForm(creature));  // la forme dépend des besoins À CET INSTANT
    if (hasNextDeadline()) ++nextDeadline;             // cette échéance est consommée
}
