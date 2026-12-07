// Creature : la créature (espèce, nom, 3 besoins, étape, forme, états) ; ne connaît ni le temps réel ni l'affichage.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "model/CreatureState.hpp"
#include "model/Need.hpp"
#include "model/Species.hpp"

class Creature {
public:
    explicit Creature(std::string name = cfg::DefaultName, const Species& kind = species::at(0));

    void update(float gameDt);                       // les besoins baissent, les états sont recalculés
    void changeNeed(NeedKind kind, float delta);
    void setNeed(NeedKind kind, float value);
    float getNeed(NeedKind kind) const;
    void evolveTo(EvolutionStage newStage, EvolutionForm newForm);

    const std::string& getName() const { return name; }
    const Species& getSpecies() const { return *speciesData; }
    EvolutionStage getStage() const { return stage; }
    EvolutionForm getForm() const { return form; }
    const std::vector<CreatureState>& getStates() const { return states; }
    bool hasState(CreatureState state) const;

    // L'état le plus important : Moribonde > Malade > le plus bas des besoins vides > les états positifs
    std::optional<CreatureState> dominantState() const;
    bool isAggressive() const;   // affamée, mais pas encore malade ou moribonde
    bool isDead() const;         // les 3 besoins à 0

private:
    Need& need(NeedKind kind);
    const Need& need(NeedKind kind) const;
    void refreshStates();

    const Species* speciesData;   // pointe dans le catalogue cfg::AllSpecies (ou une espèce de test)
    std::string name;
    Need hunger;
    Need cleanliness;
    Need happiness;
    EvolutionStage stage = EvolutionStage::Baby;
    EvolutionForm form = EvolutionForm::Neutral;
    std::vector<CreatureState> states;
};
