// Assets : trouve le dossier assets/, puis charge et garde les polices et les images (une seule fois chacune).
#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

enum class FontId {
    Title,   // Press Start 2P : titres et boutons
    Text     // VT323 : tout le reste
};

class Assets {
public:
    // Cherche dans CESICHI_ASSETS, ./assets, ../assets puis le dossier du projet ; « tried » liste les essais
    static std::optional<std::filesystem::path> findFolder(std::vector<std::filesystem::path>& tried);

    explicit Assets(std::filesystem::path folder);
    Assets(const Assets&) = delete;              // les polices pointent dans nos tampons : pas de copie
    Assets& operator=(const Assets&) = delete;

    bool loadFonts(std::string& error);           // false : message clair dans « error »
    const sf::Font& font(FontId id) const { return id == FontId::Title ? titleFont : textFont; }

    // Image relative au dossier assets/ (ex. « ui/coin.png »). Absente : une image vide, sans planter.
    const sf::Texture& texture(const std::string& file);
    bool exists(const std::string& file) const;

private:
    static bool readFile(const std::filesystem::path& path, std::vector<char>& bytes);

    std::filesystem::path folder;
    std::vector<char> titleData;   // SFML lit les polices au fur et à mesure : on garde les octets
    std::vector<char> textData;
    sf::Font titleFont;
    sf::Font textFont;
    std::map<std::string, sf::Texture> textures;
};
