// SaveData : l'instantané d'une partie (ce que SaveManager écrit sur le disque), en données simples.
#pragma once

#include <string>
#include <vector>

#include "Config.hpp"
#include "model/CreatureState.hpp"

struct SaveData {
    // Ce qui survit à la mort de la créature
    int coins = cfg::StartingCoins;
    std::vector<std::string> ownedDecors = {"meadow"};
    std::string decor = "meadow";

    // La créature (hasPet = false : rien à continuer)
    bool hasPet = false;
    std::string species = cfg::AllSpecies[0].id;   // identifiant de l'espèce (Config.hpp)
    std::string name = cfg::DefaultName;
    float hunger = cfg::InitialNeed;
    float cleanliness = cfg::InitialNeed;
    float happiness = cfg::InitialNeed;
    float gameTime = 0.f;   // l'âge, en secondes de jeu
    EvolutionStage stage = EvolutionStage::Baby;
    EvolutionForm form = EvolutionForm::Neutral;
};
