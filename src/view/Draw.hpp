// Draw : la palette, les noms affichés et les petites fonctions de dessin partagées (texte, panneau, icône...).
#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

#include "model/CreatureState.hpp"
#include "model/Species.hpp"
#include "view/Assets.hpp"

namespace draw {

namespace col {
const sf::Color Cream(252, 246, 226);
const sf::Color Paper(252, 246, 226, 238);   // panneaux posés sur le décor
const sf::Color Ink(52, 44, 84);
const sf::Color Border(86, 70, 140);
const sf::Color Muted(110, 100, 150);
const sf::Color Shadow(20, 10, 50, 80);
const sf::Color Good(40, 130, 70);
const sf::Color Bad(190, 50, 50);
const sf::Color Gold(255, 205, 60);
const sf::Color Coin(176, 112, 0);
const sf::Color Selected(255, 238, 170);
const sf::Color SelectedBorder(214, 150, 20);
}  // namespace col

enum class Align { Left, Center, Right };

// --- Texte -----------------------------------------------------------------------------------
void text(sf::RenderTarget& target, const Assets& assets, FontId font, const std::string& utf8, unsigned size,
          sf::Color color, float x, float y, Align align = Align::Left);
void outlinedText(sf::RenderTarget& target, const Assets& assets, FontId font, const std::string& utf8,
                  unsigned size, sf::Color fill, sf::Color outline, float thickness, float x, float y,
                  Align align = Align::Left);
float textWidth(const Assets& assets, FontId font, const std::string& utf8, unsigned size);
// Plus grande taille (de « from » à « to ») où le texte tient dans maxWidth
unsigned fitSize(const Assets& assets, FontId font, const std::string& utf8, unsigned from, unsigned to,
                 float maxWidth);
std::vector<std::string> wrap(const Assets& assets, FontId font, const std::string& utf8, unsigned size,
                              float maxWidth);

// --- Formes ----------------------------------------------------------------------------------
void panel(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill, sf::Color border,
           float thickness = 4.f, bool shadow = true);
void icon(sf::RenderTarget& target, const sf::Texture& texture, float x, float y, float scale,
          sf::Color tint = sf::Color::White);
void dim(sf::RenderTarget& target, sf::Uint8 alpha);   // assombrit tout l'écran (sous un menu)
void background(sf::RenderTarget& target, Assets& assets, const std::string& decor);

// --- Noms affichés ---------------------------------------------------------------------------
std::string clock(float seconds);   // « mm:ss »
std::string stageName(EvolutionStage stage);
std::string formName(EvolutionForm form);
std::string stateName(CreatureState state, const Species& kind);   // accordé : « Affamée » ou « Affamé »

}  // namespace draw
