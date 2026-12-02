#include "model/StateResolver.hpp"

#include "model/Creature.hpp"

std::vector<CreatureState> StateResolver::resolve(const Creature& creature) {
    const Need& hunger = creature.getHunger();
    const Need& cleanliness = creature.getCleanliness();
    const Need& happiness = creature.getHappiness();

    std::vector<CreatureState> states;

    // ② États simples : un par jauge -----------------------------------------
    if (hunger.isAlmostFull()) states.push_back(CreatureState::Full);
    if (cleanliness.isAlmostFull()) states.push_back(CreatureState::Clean);
    if (happiness.isAlmostFull()) states.push_back(CreatureState::Happy);

    if (hunger.isAlmostEmpty()) states.push_back(CreatureState::Hungry);
    if (cleanliness.isAlmostEmpty()) states.push_back(CreatureState::Dirty);
    if (happiness.isAlmostEmpty()) states.push_back(CreatureState::Sad);

    // ③ États combinés : on COMPTE les jauges ----------------------------------
    int full = 0;
    int empty = 0;
    for (const Need* n : {&hunger, &cleanliness, &happiness}) {
        if (n->isAlmostFull()) ++full;
        if (n->isAlmostEmpty()) ++empty;
    }

    if (full == 3) states.push_back(CreatureState::Thriving);  // les 3 jauges >= 80
    if (empty == 2) states.push_back(CreatureState::Sick);     // exactement 2 jauges <= 20
    if (empty == 3) states.push_back(CreatureState::Dying);    // les 3 jauges <= 20

    return states;
}
