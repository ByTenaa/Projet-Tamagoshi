#include "ui/Animation.hpp"

#include <stdexcept>
#include <utility>

#include "ui/Resources.hpp"

std::size_t Animation::loadFrames(const std::string& relativePrefix) {
    frames.clear();
    frames.reserve(16);   // évite de recopier les textures si le vecteur grandit
    for (int i = 0;; ++i) {
        const std::string rel = relativePrefix + std::to_string(i) + ".png";
        if (!Resources::exists(rel)) break;
        frames.emplace_back();
        if (!frames.back().loadFromFile(Resources::path(rel))) throw std::runtime_error("Image illisible : " + rel);
        frames.back().setSmooth(false);
    }
    reset();
    return frames.size();
}

void Animation::update(float dt) {
    if (frames.empty()) return;
    elapsed += dt;
    while (elapsed >= frameTime) {
        elapsed -= frameTime;
        if (index + 1 < frames.size()) {
            ++index;
        } else if (loop) {
            index = 0;
        }
    }
}

void Animation::reset() {
    elapsed = 0.f;
    index = 0;
}

const sf::Texture& Animation::getCurrentFrame() const {
    if (frames.empty()) throw std::logic_error("Animation sans image");
    return frames[index];
}

bool Animation::isFinished() const { return !loop && !frames.empty() && index + 1 >= frames.size(); }
