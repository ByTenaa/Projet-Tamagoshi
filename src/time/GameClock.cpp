#include "time/GameClock.hpp"

#include <algorithm>

float GameClock::update(float realDt) {
    const float gameDt = realDt * timeScale;
    gameSeconds += gameDt;
    return gameDt;
}

void GameClock::setGameTime(float t) { gameSeconds = std::max(0.f, t); }

void GameClock::setTimeScale(float s) { timeScale = std::max(0.01f, s); }
