// Calcule la liste des états d'une créature à partir de ses 3 jauges.
// (énoncé §7, diagramme 03)
#pragma once

#include <vector>

#include "model/CreatureState.hpp"

class Creature;

class StateResolver {
public:
    // Les états SE CUMULENT : "Repus" et "Sale" peuvent coexister.
    // Entre 20 et 80 une jauge ne donne aucun état.
    static std::vector<CreatureState> resolve(const Creature& creature);
};
