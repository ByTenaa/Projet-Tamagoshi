// EvolutionManager : décide quand la créature grandit (échéances de temps de jeu) et sous quelle forme.
#pragma once

#include <optional>
#include <vector>

#include "model/Creature.hpp"

// L'échéance suivante se déduit de l'étape : un bébé attend la 1re, un ado la 2e, un adulte plus rien.
// Revenir en arrière dans le temps (mode démo) n'annule donc jamais une évolution.
class EvolutionManager {
public:
    explicit EvolutionManager(std::vector<float> deadlines = {cfg::EvolutionDeadlines.begin(),
                                                              cfg::EvolutionDeadlines.end()});

    bool update(Creature& creature, float gameTime) const;   // une évolution au plus par appel
    bool force(Creature& creature) const;                    // évolue tout de suite (si possible)
    std::optional<float> timeUntilNext(const Creature& creature, float gameTime) const;   // vide : forme finale

    static EvolutionForm chooseForm(const Creature& creature);   // selon la moyenne des besoins

private:
    std::optional<float> nextDeadline(const Creature& creature) const;

    std::vector<float> deadlines;
};
