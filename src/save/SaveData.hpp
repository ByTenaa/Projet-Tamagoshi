// Tout ce qu'il faut pour reprendre une partie : l'état de la créature, le temps, les pièces,
// les achats et les boosts en cours. SaveData ne sait que lire / écrire du texte ;
// c'est Game qui la remplit (makeSaveData) et la relit (applySaveData).
#pragma once

#include <set>
#include <string>

#include "model/Evolution.hpp"
#include "shop/Inventory.hpp"

struct SaveData {
    static constexpr int FormatVersion = 1;

    // --- le profil du joueur (conservé quand la créature meurt) ---
    int coins = 0;
    std::set<std::string> owned;
    Equipped equipped;
    std::string theme = "meadow";

    // --- la créature en cours (absente quand elle est morte ou avant la 1re partie) ---
    bool hasCreature = false;
    std::string name;
    float hunger = 85.f;
    float cleanliness = 85.f;
    float happiness = 85.f;
    float age = 0.f;
    float gameTime = 0.f;
    int stage = 0;            // EvolutionStage
    int form = 0;             // EvolutionForm
    int nextDeadline = 0;     // indice de la prochaine échéance d'évolution
    float slowLeft = 0.f;     // boosts temporaires restants (secondes de jeu)
    float luckyLeft = 0.f;

    std::string toText() const;
    // Renvoie false si le texte n'est pas une sauvegarde valide (mauvaise version, vide...).
    // Les valeurs hors limites sont ramenées à des valeurs possibles.
    static bool fromText(const std::string& text, SaveData& out);
};
