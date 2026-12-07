// CreatureEffects : les effets dessinés autour de la créature (anneaux d'évolution, colère, crocs, « GRRR ! », bulle).
#pragma once

#include <SFML/Graphics.hpp>

#include "model/CreatureState.hpp"
#include "view/Assets.hpp"

// body : le milieu des pieds à l'écran ; headY : le haut de la tête à l'écran ; time : secondes (animations)
namespace effects {

void evolutionRings(sf::RenderTarget& target, sf::Vector2f body, float progress);   // progress : 0 -> 1
void angerAura(sf::RenderTarget& target, sf::Vector2f body, float headY, float time);  // halo rouge et fumée
void fangs(sf::RenderTarget& target, sf::Vector2f body);
void growl(sf::RenderTarget& target, Assets& assets, sf::Vector2f body, float headY, float time);
void thoughtBubble(sf::RenderTarget& target, Assets& assets, float x, float headY, float time, CreatureState state);
const char* stateIcon(CreatureState state);   // « ui/state_xxx.png »

}  // namespace effects
