// CreatureState, EvolutionStage, EvolutionForm : les états d'une créature et ses étapes de croissance.
#pragma once

// Les 9 états. Les 6 premiers viennent d'un seul besoin, les 3 derniers d'une combinaison.
enum class CreatureState {
    Full,       // Repue        : faim >= 80
    Clean,      // Propre       : propreté >= 80
    Happy,      // Heureuse     : bonheur >= 80
    Hungry,     // Affamée      : faim <= 20
    Dirty,      // Sale         : propreté <= 20
    Sad,        // Triste       : bonheur <= 20
    Thriving,   // En pleine forme : les 3 besoins >= 80
    Sick,       // Malade       : exactement 2 besoins <= 20
    Dying       // Moribonde    : les 3 besoins <= 20
};

enum class EvolutionStage { Baby, Teen, Adult };

// La forme dépend de la moyenne des besoins au moment d'évoluer (un bébé est toujours neutre)
enum class EvolutionForm { Neutral, Favorable, Unfavorable };
