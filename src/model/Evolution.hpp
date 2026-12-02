// Stades et formes d'évolution (énoncé §8, diagramme 04).
#pragma once

#include <string>

// Le stade dit "où" en est la créature dans sa vie : Bébé -> Ado -> Adulte.
enum class EvolutionStage { Baby, Teen, Adult };

// La forme dit "comment" elle a évolué (selon ses besoins à l'échéance).
enum class EvolutionForm { Neutral, Favorable, Unfavorable };

inline std::string toString(EvolutionStage s) {
    switch (s) {
        case EvolutionStage::Baby: return "Bébé";
        case EvolutionStage::Teen: return "Ado";
        case EvolutionStage::Adult: return "Adulte";
    }
    return "?";
}

inline std::string toString(EvolutionForm f) {
    switch (f) {
        case EvolutionForm::Neutral: return "neutre";
        case EvolutionForm::Favorable: return "favorable";
        case EvolutionForm::Unfavorable: return "défavorable";
    }
    return "?";
}

// Clé utilisée pour retrouver les images : "baby", "teen_favorable", "adult_neutral"...
// (le Bébé n'a pas de forme : il n'a pas encore évolué).
inline std::string spriteKey(EvolutionStage stage, EvolutionForm form) {
    if (stage == EvolutionStage::Baby) return "baby";
    std::string key = (stage == EvolutionStage::Teen) ? "teen_" : "adult_";
    switch (form) {
        case EvolutionForm::Neutral: key += "neutral"; break;
        case EvolutionForm::Favorable: key += "favorable"; break;
        case EvolutionForm::Unfavorable: key += "unfavorable"; break;
    }
    return key;
}
