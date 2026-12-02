#include "shop/ActiveBoosts.hpp"

#include <algorithm>

#include "Config.hpp"

void ActiveBoosts::update(float gameDt) {
    slowLeft = std::max(0.f, slowLeft - gameDt);
    luckyLeft = std::max(0.f, luckyLeft - gameDt);
}

void ActiveBoosts::activate(BoostEffect effect) {
    if (effect == BoostEffect::SlowDecay) slowLeft += cfg::SlowDecayDuration;
    if (effect == BoostEffect::Lucky) luckyLeft += cfg::LuckyDuration;
}

float ActiveBoosts::getDecayFactor() const { return slowLeft > 0.f ? cfg::SlowDecayFactor : 1.f; }

int ActiveBoosts::getCoinMultiplier() const { return luckyLeft > 0.f ? 2 : 1; }

void ActiveBoosts::set(float slowSeconds, float luckySeconds) {
    slowLeft = std::max(0.f, slowSeconds);
    luckyLeft = std::max(0.f, luckySeconds);
}
