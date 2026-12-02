// Les paramètres du joueur (écran « Paramètres »). Ils sont enregistrés dans un petit fichier texte
// à part, pour survivre même si on efface la sauvegarde de la partie.
#pragma once

#include <string>

struct Settings {
    bool fullscreen = false;    // plein écran (touche F11 partout dans le jeu)
    bool vsync = true;          // synchronisation verticale (sinon : 60 images/s maximum)
    bool autosave = true;       // sauvegarde automatique pendant la partie

    std::string toText() const;
    // Lit un texte « clé=valeur » ; ce qui manque ou est invalide garde la valeur par défaut.
    static Settings fromText(const std::string& text);
};
