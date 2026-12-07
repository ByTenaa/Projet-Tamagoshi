// Need : un besoin de la créature (faim, propreté ou bonheur), borné entre 0 et 100, qui baisse avec le temps.
#pragma once

#include "Config.hpp"

enum class NeedKind { Hunger, Cleanliness, Happiness };

class Need {
public:
    explicit Need(float decayPerSecond, float value = cfg::InitialNeed);

    void change(float delta);           // ajoute (ou retire) puis borne entre 0 et 100
    void setValue(float newValue);      // borne aussi
    void decay(float gameDt);           // perte naturelle pendant gameDt secondes de jeu

    float getValue() const { return value; }
    bool isAlmostFull() const { return value >= cfg::AlmostFullThreshold; }
    bool isAlmostEmpty() const { return value <= cfg::AlmostEmptyThreshold; }

private:
    float value;
    float decayPerSecond;
};
