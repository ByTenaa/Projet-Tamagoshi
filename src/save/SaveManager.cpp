#include "save/SaveManager.hpp"

#include <cstdlib>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {
const char* SaveFile = "partie.sav";
const char* SettingsFile = "reglages.cfg";
}  // namespace

fs::path SaveManager::defaultDirectory() {
    if (const char* env = std::getenv("CESICHI_SAVE_DIR")) return fs::path(env);
#if defined(_WIN32)
    if (const char* appdata = std::getenv("APPDATA")) return fs::path(appdata) / "Cesichi";
#elif defined(__APPLE__)
    if (const char* home = std::getenv("HOME")) return fs::path(home) / "Library" / "Application Support" / "Cesichi";
#else
    if (const char* xdg = std::getenv("XDG_DATA_HOME")) return fs::path(xdg) / "Cesichi";
    if (const char* home = std::getenv("HOME")) return fs::path(home) / ".local" / "share" / "Cesichi";
#endif
    return fs::path("save");   // dernier recours : à côté du jeu
}

SaveManager::SaveManager(fs::path dir) : directory(std::move(dir)) {}

bool SaveManager::readFile(const fs::path& path, std::string& text) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::ostringstream buf;
    buf << in.rdbuf();
    text = buf.str();
    return true;
}

// On écrit dans un fichier temporaire puis on le renomme : si le jeu est fermé en pleine écriture,
// l'ancienne sauvegarde reste intacte.
bool SaveManager::writeFile(const fs::path& path, const std::string& text) const {
    std::error_code ec;
    fs::create_directories(directory, ec);
    const fs::path tmp = path.string() + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << text;
        out.flush();
        if (!out) return false;
    }
    fs::rename(tmp, path, ec);
    if (ec) {                       // certains systèmes refusent d'écraser : on supprime puis on renomme
        fs::remove(path, ec);
        fs::rename(tmp, path, ec);
    }
    return !ec;
}

bool SaveManager::saveExists() const {
    SaveData probe;
    return load(probe) && probe.hasCreature;
}

bool SaveManager::save(const SaveData& data) const { return writeFile(directory / SaveFile, data.toText()); }

bool SaveManager::load(SaveData& data) const {
    std::string text;
    if (!readFile(directory / SaveFile, text)) return false;
    return SaveData::fromText(text, data);
}

bool SaveManager::erase() const {
    std::error_code ec;
    fs::remove(directory / SaveFile, ec);
    return !ec;
}

Settings SaveManager::loadSettings() const {
    std::string text;
    if (!readFile(directory / SettingsFile, text)) return Settings{};
    return Settings::fromText(text);
}

bool SaveManager::saveSettings(const Settings& settings) const {
    return writeFile(directory / SettingsFile, settings.toText());
}
