// Chargement (et mise en cache) des polices et des images du dossier assets/.
// Le dossier est cherché à plusieurs endroits pour que le jeu marche aussi bien
// lancé depuis VS Code, depuis le dossier build ou depuis l'explorateur de fichiers.
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

class Resources {
public:
    enum class FontId {
        Pixel,   // Press Start 2P : titres et boutons
        Text     // VT323 : textes courants
    };

    static const sf::Font& font(FontId id);
    // Ex. texture("ui/state_happy.png"). Chargée une seule fois, sans lissage (pixel-art).
    static const sf::Texture& texture(const std::string& relativePath);
    // Chemin complet d'un fichier d'assets (lève std::runtime_error s'il est introuvable).
    static std::string path(const std::string& relativePath);
    static bool exists(const std::string& relativePath);

private:
    static const std::string& root();   // dossier assets/ trouvé une fois pour toutes
};
