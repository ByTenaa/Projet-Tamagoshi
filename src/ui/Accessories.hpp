// Pose les accessoires achetés (chapeau, lunettes, nœud...) sur la créature.
//
// Chaque image de la créature a ses « points d'accroche » (sommet de la tête, yeux, cou) enregistrés par
// tools/make_assets.py dans creature/anchors.txt ; chaque accessoire a son point de pose dans
// accessories/pivots.txt. Les accessoires suivent donc exactement la créature quand elle saute, s'écrase
// ou tremble, et ils ont la bonne taille pour chaque stade (Bébé, Ado, Adulte).
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "model/Evolution.hpp"
#include "shop/Inventory.hpp"

struct FrameAnchor {
    float cx;      // centre horizontal du corps
    float top;     // sommet de la tête
    float eye;     // hauteur des yeux
    float eyeDx;   // écart entre le centre et chaque oeil
    float neck;    // hauteur du cou
    float rx;      // demi-largeur du corps
};

namespace accessories {

// Points d'accroche d'une image : spriteKey = "teen_favorable", animation = "idle", frame = 0...
// Renvoie nullptr si l'image n'est pas dans le fichier.
const FrameAnchor* anchorFor(const std::string& spriteKey, const std::string& animation, std::size_t frame);

// Dessine les accessoires portés. frameTopLeft : position à l'écran du coin haut-gauche de l'image 56x56
// de la créature ; scale : agrandissement de cette image.
void draw(sf::RenderTarget& target, const Equipped& worn, EvolutionStage stage, const FrameAnchor& anchor,
          sf::Vector2f frameTopLeft, float scale, sf::Color tint = sf::Color::White);

}  // namespace accessories
