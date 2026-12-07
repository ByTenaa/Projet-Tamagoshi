#include "model/Need.hpp"

#include <algorithm>

Need::Need(float decayPerSecond, float value) : value(0.f), decayPerSecond(decayPerSecond) {
    setValue(value);
}

void Need::change(float delta) {
    setValue(value + delta);
}

void Need::setValue(float newValue) {
    value = std::clamp(newValue, cfg::NeedMin, cfg::NeedMax);
}

void Need::decay(float gameDt) {
    change(-decayPerSecond * gameDt);
}
