#include "model/GameClock.hpp"

#include <algorithm>

float GameClock::advance(float realDt) {
    const float gameDt = realDt * scale;
    gameTime += gameDt;
    return gameDt;
}

void GameClock::setGameTime(float seconds) {
    gameTime = std::max(0.f, seconds);
}
