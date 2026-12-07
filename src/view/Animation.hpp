// Animation : une suite d'images qui défilent en boucle (une image toutes les 0,22 s).
#pragma once

#include <SFML/Graphics/Texture.hpp>
#include <vector>

#include "Config.hpp"

class Animation {
public:
    Animation() = default;
    explicit Animation(std::vector<const sf::Texture*> frames, float frameTime = cfg::FrameTime);

    void update(float dt);
    void reset();
    bool isEmpty() const { return frames.empty(); }
    const sf::Texture* currentFrame() const;   // nullptr si aucune image

private:
    std::vector<const sf::Texture*> frames;
    float frameTime = cfg::FrameTime;
    float elapsed = 0.f;
    std::size_t index = 0;
};
