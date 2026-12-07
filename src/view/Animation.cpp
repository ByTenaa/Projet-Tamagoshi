#include "view/Animation.hpp"

#include <utility>

Animation::Animation(std::vector<const sf::Texture*> frames, float frameTime)
    : frames(std::move(frames)), frameTime(frameTime) {}

void Animation::update(float dt) {
    if (frames.empty()) return;
    elapsed += dt;
    while (elapsed >= frameTime) {
        elapsed -= frameTime;
        index = (index + 1) % frames.size();
    }
}

void Animation::reset() {
    elapsed = 0.f;
    index = 0;
}

const sf::Texture* Animation::currentFrame() const {
    return frames.empty() ? nullptr : frames[index];
}
