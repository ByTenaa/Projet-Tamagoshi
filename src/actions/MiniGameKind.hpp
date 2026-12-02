// Les mini-jeux disponibles. L'ordre est celui de Config.hpp (MiniGameCoinFactor) et de l'écran de choix.
#pragma once

#include <string>

enum class MiniGameKind { RockPaperScissors, Catch, Memory, Echo };

constexpr int MiniGameKindCount = 4;

inline std::string toString(MiniGameKind kind) {
    switch (kind) {
        case MiniGameKind::RockPaperScissors: return "Chifoumi";
        case MiniGameKind::Catch: return "Attrape-pommes";
        case MiniGameKind::Memory: return "Memory";
        case MiniGameKind::Echo: return "Écho";
    }
    return "?";
}

inline std::string description(MiniGameKind kind) {
    switch (kind) {
        case MiniGameKind::RockPaperScissors: return "Pierre, feuille, ciseaux en 3 manches.";
        case MiniGameKind::Catch: return "Rattrape les pommes, évite les pourries.";
        case MiniGameKind::Memory: return "Retrouve les 6 paires de cartes.";
        case MiniGameKind::Echo: return "Répète la suite de couleurs de plus en plus longue.";
    }
    return "";
}

inline std::string iconFile(MiniGameKind kind) {
    switch (kind) {
        case MiniGameKind::RockPaperScissors: return "ui/game_rps.png";
        case MiniGameKind::Catch: return "ui/game_catch.png";
        case MiniGameKind::Memory: return "ui/game_memory.png";
        case MiniGameKind::Echo: return "ui/game_simon.png";
    }
    return "";
}
