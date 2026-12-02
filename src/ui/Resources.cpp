#include "ui/Resources.hpp"

#include <cstdlib>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace fs = std::filesystem;

const std::string& Resources::root() {
    static const std::string found = [] {
        std::vector<fs::path> candidates;
        if (const char* env = std::getenv("CESICHI_ASSETS")) candidates.emplace_back(env);
        candidates.emplace_back("assets");            // lancé depuis la racine du projet
        candidates.emplace_back("../assets");         // lancé depuis build/
        candidates.emplace_back("../../assets");
#ifdef CESICHI_ASSET_DIR
        candidates.emplace_back(CESICHI_ASSET_DIR);   // chemin absolu fixé par CMake
#endif
        std::string tried;
        for (const auto& c : candidates) {
            std::error_code ec;
            if (fs::exists(c / "fonts" / "PressStart2P-Regular.ttf", ec)) return c.string();
            tried += "\n  - " + c.string();
        }
        throw std::runtime_error("Dossier 'assets' introuvable. Chemins essayés :" + tried +
                                 "\nLance le jeu depuis la racine du projet.");
    }();
    return found;
}

std::string Resources::path(const std::string& relativePath) {
    return (fs::path(root()) / relativePath).string();
}

bool Resources::exists(const std::string& relativePath) {
    std::error_code ec;
    return fs::exists(fs::path(root()) / relativePath, ec);
}

const sf::Font& Resources::font(FontId id) {
    static std::map<FontId, sf::Font> fonts;
    auto it = fonts.find(id);
    if (it == fonts.end()) {
        const char* file = (id == FontId::Pixel) ? "fonts/PressStart2P-Regular.ttf" : "fonts/VT323-Regular.ttf";
        sf::Font f;
        if (!f.loadFromFile(path(file))) throw std::runtime_error(std::string("Police introuvable : ") + file);
        f.setSmooth(false);
        it = fonts.emplace(id, std::move(f)).first;
    }
    return it->second;
}

const sf::Texture& Resources::texture(const std::string& relativePath) {
    static std::map<std::string, sf::Texture> textures;   // les références restent valides
    auto it = textures.find(relativePath);
    if (it == textures.end()) {
        sf::Texture t;
        if (!t.loadFromFile(path(relativePath))) throw std::runtime_error("Image introuvable : " + relativePath);
        t.setSmooth(false);
        it = textures.emplace(relativePath, std::move(t)).first;
    }
    return it->second;
}
