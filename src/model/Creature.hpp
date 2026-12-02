// La créature : son nom, son âge, ses 3 besoins, son stade et sa forme.
// (énoncé §4, §5, §7, §8 - diagrammes 02, 03, 04)
#pragma once

#include <string>
#include <vector>

#include "actions/MiniGameResult.hpp"
#include "model/CreatureState.hpp"
#include "model/Evolution.hpp"
#include "model/Need.hpp"

class Creature {
public:
    explicit Creature(std::string name = cfg::DefaultName);

    // Le temps passe : les besoins baissent, l'âge augmente, les états sont recalculés.
    // dt est en SECONDES DE JEU (déjà multiplié par la vitesse du GameClock).
    // decayFactor : multiplie la vitesse de baisse des besoins (1 = normal ; 0,5 avec la potion de lenteur).
    // L'âge, lui, avance toujours à la vitesse normale.
    void update(float dt, float decayFactor = 1.f);

    // Effets des actions du joueur (énoncé §5)
    void feed();                      // faim +, bonheur un peu +
    void clean();                     // propreté +
    void play(MiniGameResult result); // bonheur + (selon le résultat), un peu de faim/propreté -

    // Appelée par l'EvolutionManager (énoncé §8)
    // On dérange la créature (clic dessus). Si elle a faim, elle MORD : le bonheur baisse. Renvoie true si elle a mordu.
    bool provoke();
    void evolveTo(EvolutionStage newStage, EvolutionForm newForm);

    // --- Accesseurs --------------------------------------------------------
    const std::string& getName() const { return name; }
    float getAge() const { return age; }
    void setAge(float seconds) { age = seconds; }      // utilisé par le mode démo
    EvolutionStage getStage() const { return stage; }
    EvolutionForm getForm() const { return form; }
    const std::vector<CreatureState>& getStates() const { return states; }
    bool hasState(CreatureState s) const;

    const Need& getHunger() const { return hunger; }
    const Need& getCleanliness() const { return cleanliness; }
    const Need& getHappiness() const { return happiness; }
    const Need& getNeed(NeedKind kind) const;
    Need& getNeed(NeedKind kind);                      // non-const : le mode démo règle les jauges
    Need& getHunger() { return hunger; }
    Need& getCleanliness() { return cleanliness; }
    Need& getHappiness() { return happiness; }

    // BONUS (hors diagramme) : la créature meurt si les 3 jauges sont à 0.
    bool isDead() const;

private:
    void refreshStates();             // states = StateResolver::resolve(*this)

    std::string name;
    Need hunger;
    Need cleanliness;
    Need happiness;
    float age;                        // en secondes de jeu
    EvolutionStage stage;
    EvolutionForm form;
    std::vector<CreatureState> states;
};
