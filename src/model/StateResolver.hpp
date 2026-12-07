// StateResolver : calcule la liste des états à partir des 3 valeurs de besoins (règles du jeu, sans mémoire).
#pragma once

#include <vector>

#include "model/CreatureState.hpp"

class StateResolver {
public:
    static std::vector<CreatureState> resolve(float hunger, float cleanliness, float happiness);
};
