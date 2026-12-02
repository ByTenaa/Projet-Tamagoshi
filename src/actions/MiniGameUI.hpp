// Éléments d'affichage communs aux mini-jeux : le cadre avec son titre et l'écran de résultat.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "actions/MiniGameResult.hpp"

namespace minigame_ui {

// Fond assombri + grand cadre crème avec le titre du jeu.
void frame(sf::RenderTarget& window, const sf::FloatRect& rect, const std::string& title);

// Écran de fin : VICTOIRE / ÉGALITÉ / DÉFAITE, une ligne de score, une ligne de commentaire.
void resultScreen(sf::RenderTarget& window, MiniGameResult result, const std::string& statLine,
                  const std::string& flavorLine, float top);

// Texte discret sous le jeu (consignes).
void hint(sf::RenderTarget& window, const std::string& text, float y);

}  // namespace minigame_ui
