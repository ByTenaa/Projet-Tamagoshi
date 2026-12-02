// Un besoin = une jauge entre 0 et 100 qui se vide avec le temps.
// (énoncé §4, diagramme 02)
#pragma once

#include <string>

#include "Config.hpp"

// Permet de désigner une jauge (mode démo, interface...) sans copier de code.
enum class NeedKind { Hunger, Cleanliness, Happiness };

class Need {
public:
    Need(std::string name, float decayPerSecond, float initialValue = cfg::InitialNeed);

    void update(float dt);             // la jauge baisse de decayPerSecond * dt
    void increase(float amount);       // +amount, plafonné à 100
    void decrease(float amount);       // -amount, plancher à 0
    void setValue(float v);            // valeur absolue (mode démo), bornée à [0, 100]

    float getValue() const { return value; }
    float getRatio() const { return value / cfg::NeedMax; }   // 0.0 .. 1.0 (pour les barres)
    bool isAlmostFull() const { return value >= cfg::AlmostFullThreshold; }    // >= 80
    bool isAlmostEmpty() const { return value <= cfg::AlmostEmptyThreshold; }  // <= 20
    const std::string& getName() const { return name; }

private:
    std::string name;
    float value;
    float decayPerSecond;
};
