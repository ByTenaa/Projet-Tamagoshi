// main.cpp : point d'entrée ; trouve les images, prévient clairement s'il en manque, puis lance le jeu.
#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

#include "app/Game.hpp"
#include "app/Scenario.hpp"
#include "save/SaveManager.hpp"
#include "view/Assets.hpp"

#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace {
// Le jeu n'a pas de console sous Windows : on montre aussi l'erreur dans une boîte de dialogue
void showError(const std::string& utf8) {
    std::cerr << utf8 << '\n';
#ifdef _WIN32
    const std::wstring wide = sf::String::fromUtf8(utf8.begin(), utf8.end()).toWideString();
    MessageBoxW(nullptr, wide.c_str(), L"Cesichi", MB_ICONERROR | MB_OK);
#endif
}
}  // namespace

int main() {
    try {
        std::vector<std::filesystem::path> tried;
        const auto folder = Assets::findFolder(tried);
        if (!folder) {
            std::string message = "Dossier 'assets' introuvable. Chemins essayés :";
            for (const auto& path : tried) message += "\n  - " + path.u8string();
            showError(message);
            return EXIT_FAILURE;
        }
        Assets assets(*folder);
        std::string error;
        if (!assets.loadFonts(error)) {
            showError(error);
            return EXIT_FAILURE;
        }
        Scenario scenario;
        if (const char* file = std::getenv("CESICHI_SCENARIO"); file && *file) {
            scenario = Scenario::load(file, error);
            if (!error.empty()) {
                showError(error);
                return EXIT_FAILURE;
            }
        }
        Game game(assets, SaveManager{}, std::move(scenario));
        game.run();
        return EXIT_SUCCESS;
    } catch (const std::exception& e) {
        showError(std::string("Erreur inattendue : ") + e.what());
        return EXIT_FAILURE;
    }
}
