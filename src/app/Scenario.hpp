// Scenario : rejoue un fichier d'actions (touches, clics, texte, captures d'écran) pour tester le jeu à l'écran.
#pragma once

#include <SFML/System/String.hpp>
#include <SFML/Window/Event.hpp>
#include <filesystem>
#include <string>
#include <vector>

// Exemple de fichier (une action par ligne) :
//   wait 1.5        attendre 1,5 s
//   key N           appuyer sur N (aussi : key shift+F, key Enter, key Escape, key F1, key Up...)
//   text Bob        taper du texte
//   click 480 300   cliquer à cet endroit
//   move 480 300    déplacer la souris (survol)
//   shot menu.png   enregistrer une capture d'écran
//   quit            fermer le jeu
class Scenario {
public:
    struct Step {
        float at = 0.f;            // secondes depuis le lancement
        sf::Event event{};
        bool capture = false;      // capture d'écran dans « file »
        bool quit = false;
        std::string file;
    };

    Scenario() = default;
    static Scenario load(const std::filesystem::path& file, std::string& error);

    bool isActive() const { return !steps.empty(); }
    void advance(float realDt) { time += realDt; }
    std::vector<Step> takeDue();   // les actions dont l'heure est venue

private:
    std::vector<Step> steps;
    std::size_t next = 0;
    float time = 0.f;
};
