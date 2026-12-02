// Petites fonctions de dessin partagées par l'interface et le mini-jeu.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "ui/Resources.hpp"

namespace draw {

// Palette de l'interface (style console rétro, comme la maquette de l'énoncé)
namespace col {
const sf::Color Cream(252, 246, 226);
const sf::Color Ink(52, 44, 84);
const sf::Color Border(86, 70, 140);
const sf::Color Shadow(20, 10, 50, 80);
const sf::Color Dim(0, 0, 0, 120);
const sf::Color Good(80, 200, 90);
const sf::Color Bad(230, 70, 70);
const sf::Color Gold(255, 205, 60);
}  // namespace col

enum class Align { Left, Center, Right };

// Texte UTF-8 (accents OK). (x, y) est le coin haut-gauche, ou le milieu / la droite selon Align.
void text(sf::RenderTarget& target, const std::string& utf8, Resources::FontId font, unsigned size,
          sf::Color color, float x, float y, Align align = Align::Left);

float textWidth(const std::string& utf8, Resources::FontId font, unsigned size);

// Coupe un texte en lignes qui tiennent chacune dans maxWidth pixels (aux espaces).
std::vector<std::string> wrapText(const std::string& utf8, Resources::FontId font, unsigned size, float maxWidth);

// Panneau rectangulaire avec bordure et ombre portée.
void panel(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill, sf::Color border,
           float thickness = 4.f, bool shadow = true);

// Icône (coin haut-gauche en x, y), agrandie sans lissage.
void icon(sf::RenderTarget& target, const sf::Texture& texture, float x, float y, float scale,
          sf::Color tint = sf::Color::White);

}  // namespace draw
