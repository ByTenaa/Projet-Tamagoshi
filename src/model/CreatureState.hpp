// États de la créature (énoncé §7, diagramme 03).
#pragma once

#include <string>

enum class CreatureState {
    Happy,     // Heureuse        : bonheur  >= 80
    Full,      // Repus           : faim     >= 80
    Clean,     // Propre          : propreté >= 80
    Thriving,  // En pleine forme : les 3 jauges >= 80
    Sad,       // Triste          : bonheur  <= 20
    Hungry,    // Affamée         : faim     <= 20
    Dirty,     // Sale            : propreté <= 20
    Sick,      // Malade          : exactement 2 jauges <= 20
    Dying      // Moribonde       : les 3 jauges <= 20
};

// Nom français affiché à l'écran.
inline std::string toString(CreatureState s) {
    switch (s) {
        case CreatureState::Happy: return "Heureuse";
        case CreatureState::Full: return "Repus";
        case CreatureState::Clean: return "Propre";
        case CreatureState::Thriving: return "En pleine forme";
        case CreatureState::Sad: return "Triste";
        case CreatureState::Hungry: return "Affamée";
        case CreatureState::Dirty: return "Sale";
        case CreatureState::Sick: return "Malade";
        case CreatureState::Dying: return "Moribonde";
    }
    return "?";
}

// Nom du fichier d'icône (assets/ui/state_<nom>.png).
inline std::string iconName(CreatureState s) {
    switch (s) {
        case CreatureState::Happy: return "happy";
        case CreatureState::Full: return "full";
        case CreatureState::Clean: return "clean";
        case CreatureState::Thriving: return "thriving";
        case CreatureState::Sad: return "sad";
        case CreatureState::Hungry: return "hungry";
        case CreatureState::Dirty: return "dirty";
        case CreatureState::Sick: return "sick";
        case CreatureState::Dying: return "dying";
    }
    return "happy";
}
