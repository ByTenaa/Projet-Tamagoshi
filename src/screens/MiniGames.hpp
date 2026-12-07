// MiniGames : la liste des mini-jeux proposés par « Jouer » ; pour en ajouter un, une ligne dans MiniGames.cpp.
#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "screens/Screen.hpp"

struct MiniGameEntry {
    std::string label;   // affiché dans le menu « À quoi jouer ? »
    char key;            // raccourci dans ce menu : une lettre majuscule ('C' pour Chifoumi)
    std::function<std::unique_ptr<Screen>(Context&)> create;   // ouvre l'écran du mini-jeu
};

const std::vector<MiniGameEntry>& miniGames();
