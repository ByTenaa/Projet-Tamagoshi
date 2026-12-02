// Gère les ÉCHÉANCES d'évolution : quand le temps de jeu atteint une échéance,
// on EXAMINE les besoins à cet instant précis, on en déduit la forme
// (favorable / neutre / défavorable) et on fait évoluer la créature.
// (énoncé §8, diagrammes 04 et 05)
#pragma once

#include <vector>

#include "model/Creature.hpp"

class EvolutionManager {
public:
    EvolutionManager();                                   // échéances de Config.hpp
    explicit EvolutionManager(std::vector<float> deadlines);

    // Appelée à chaque image. Si le temps de jeu a atteint la prochaine échéance, la créature évolue.
    // (au plus UNE évolution par appel)
    void update(Creature& creature, float gameTime);

    // Examine les besoins MAINTENANT et décide de la forme :
    //   score >= 65 -> Favorable ; score < 35 -> Défavorable ; sinon Neutre.
    EvolutionForm determineForm(const Creature& creature) const;

    // Score = moyenne des 3 jauges (0 à 100).
    static float computeScore(const Creature& creature);

    // Mode démo : évolue tout de suite, sans attendre l'échéance (sans effet si déjà Adulte).
    void forceEvolution(Creature& creature);

    // Remet les échéances à zéro (nouvelle créature, scénario de test).
    void reset();

    // Pour l'affichage.
    // Pour la sauvegarde : indice de la prochaine échéance (0 = aucune évolution encore faite).
    int getNextDeadlineIndex() const { return nextDeadline; }
    void setNextDeadlineIndex(int index);
    bool hasNextDeadline() const { return nextDeadline < static_cast<int>(deadlines.size()); }
    float getNextDeadline() const { return deadlines[nextDeadline]; }   // à n'appeler que si hasNextDeadline()

private:
    void evolve(Creature& creature);     // forme selon les besoins + stade suivant

    std::vector<float> deadlines;        // en secondes de jeu, par ordre croissant
    int nextDeadline = 0;                // indice de la prochaine échéance
};
