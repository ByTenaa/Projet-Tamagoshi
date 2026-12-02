#include "model/Need.hpp"

#include <algorithm>
#include <utility>

Need::Need(std::string name, float decayPerSecond, float initialValue)
    : name(std::move(name)), value(initialValue), decayPerSecond(decayPerSecond) {
    setValue(initialValue);  // borne la valeur de départ
}

void Need::update(float dt) { decrease(decayPerSecond * dt); }

void Need::increase(float amount) { setValue(value + amount); }

void Need::decrease(float amount) { setValue(value - amount); }

void Need::setValue(float v) { value = std::clamp(v, 0.f, cfg::NeedMax); }
