#include "view/Assets.hpp"

#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <utility>

namespace fs = std::filesystem;

std::optional<fs::path> Assets::findFolder(std::vector<fs::path>& tried) {
    std::vector<fs::path> candidates;
    if (const char* custom = std::getenv("CESICHI_ASSETS"); custom && *custom) candidates.emplace_back(custom);
    candidates.emplace_back("assets");
    candidates.emplace_back("../assets");
#ifdef CESICHI_ASSETS_DIR
    candidates.emplace_back(CESICHI_ASSETS_DIR);
#endif
    for (const fs::path& candidate : candidates) {
        std::error_code error;
        tried.push_back(fs::absolute(candidate, error).lexically_normal());
        if (fs::is_directory(candidate / "fonts", error)) return candidate;
    }
    return std::nullopt;
}

Assets::Assets(fs::path folder) : folder(std::move(folder)) {}

bool Assets::loadFonts(std::string& error) {
    const std::pair<const char*, std::vector<char>*> files[] = {{"fonts/PressStart2P-Regular.ttf", &titleData},
                                                                {"fonts/VT323-Regular.ttf", &textData}};
    for (const auto& [file, data] : files) {
        if (!readFile(folder / file, *data)) {
            error = "Police introuvable : " + (folder / file).u8string();
            return false;
        }
    }
    if (!titleFont.loadFromMemory(titleData.data(), titleData.size()) ||
        !textFont.loadFromMemory(textData.data(), textData.size())) {
        error = "Police illisible dans " + (folder / "fonts").u8string();
        return false;
    }
    return true;
}

const sf::Texture& Assets::texture(const std::string& file) {
    auto found = textures.find(file);
    if (found != textures.end()) return found->second;

    sf::Texture& texture = textures[file];
    std::vector<char> bytes;
    if (readFile(folder / file, bytes) && texture.loadFromMemory(bytes.data(), bytes.size())) {
        texture.setSmooth(false);   // pixel art : pas de flou à l'agrandissement
    } else {
        std::cerr << "Image introuvable : " << (folder / file).u8string() << '\n';
    }
    return texture;
}

bool Assets::exists(const std::string& file) const {
    std::error_code error;
    return fs::is_regular_file(folder / file, error);
}

// Lecture en octets : marche aussi avec des accents dans le chemin, sous Windows
bool Assets::readFile(const fs::path& path, std::vector<char>& bytes) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    bytes.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    return !bytes.empty();
}
