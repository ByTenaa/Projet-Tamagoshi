// Une animation = une suite d'images (frames) jouées à intervalle régulier.
// (énoncé §3, diagramme 08)
#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

class Animation {
public:
    Animation() = default;
    explicit Animation(float frameTime, bool loop = true) : frameTime(frameTime), loop(loop) {}

    // Charge <prefix>0.png, <prefix>1.png, ... tant que le fichier existe. Retourne le nombre d'images.
    std::size_t loadFrames(const std::string& relativePrefix);

    void update(float dt);                      // fait avancer l'animation
    void reset();                               // repart de la première image
    const sf::Texture& getCurrentFrame() const; // image à afficher maintenant
    std::size_t getFrameCount() const { return frames.size(); }
    std::size_t getFrameIndex() const { return index; }   // numéro de l'image affichée (pour poser les accessoires)
    bool isFinished() const;                    // vrai si une animation sans boucle est terminée

private:
    std::vector<sf::Texture> frames;
    float frameTime = 0.2f;
    bool loop = true;
    float elapsed = 0.f;
    std::size_t index = 0;
};
