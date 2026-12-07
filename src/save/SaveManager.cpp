#include "save/SaveManager.hpp"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <locale>
#include <sstream>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

namespace {
// Lit une variable d'environnement en chemin (en UTF-16 sous Windows : accents des noms d'utilisateur)
std::optional<fs::path> envPath(const char* name) {
#ifdef _WIN32
    const std::wstring wide(name, name + std::char_traits<char>::length(name));
    const wchar_t* value = _wgetenv(wide.c_str());
#else
    const char* value = std::getenv(name);
#endif
    if (!value || !*value) return std::nullopt;
    return fs::path(value);
}

template <typename T>
bool parseNumber(const std::string& text, T& out) {
    std::istringstream in(text);
    in.imbue(std::locale::classic());   // toujours un point décimal, quelle que soit la langue du système
    T value{};
    if (!(in >> value)) return false;
    if constexpr (std::is_floating_point_v<T>) {
        if (!std::isfinite(value)) return false;
    }
    out = value;
    return true;
}

template <typename Enum>
void parseEnum(const std::string& text, Enum& out, int count) {
    int value = 0;
    if (parseNumber(text, value) && value >= 0 && value < count) out = static_cast<Enum>(value);
}
}  // namespace

SaveManager::SaveManager(fs::path folder) : folder(std::move(folder)) {}

bool SaveManager::save(const SaveData& data) const {
    std::error_code error;
    fs::create_directories(folder, error);
    const fs::path file = getFile();
    fs::path temporary = file;
    temporary += ".tmp";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) return false;
        out << toText(data);
        if (!out.flush()) return false;
    }
    // Renommer est presque instantané : une coupure en pleine écriture ne laisse pas un fichier à moitié écrit
    fs::rename(temporary, file, error);
    if (error) {
        fs::remove(file, error);
        fs::rename(temporary, file, error);
    }
    return !error;
}

std::optional<SaveData> SaveManager::load() const {
    std::ifstream in(getFile(), std::ios::binary);
    if (!in) return std::nullopt;
    std::ostringstream content;
    content << in.rdbuf();
    return fromText(content.str());
}

bool SaveManager::exists() const {
    std::error_code error;
    return fs::is_regular_file(getFile(), error);
}

fs::path SaveManager::defaultFolder() {
    if (auto custom = envPath("CESICHI_SAVE_DIR")) return *custom;
#if defined(_WIN32)
    if (auto appData = envPath("APPDATA")) return *appData / "Cesichi";
#elif defined(__APPLE__)
    if (auto home = envPath("HOME")) return *home / "Library" / "Application Support" / "Cesichi";
#else
    if (auto xdg = envPath("XDG_DATA_HOME")) return *xdg / "Cesichi";
    if (auto home = envPath("HOME")) return *home / ".local" / "share" / "Cesichi";
#endif
    return fs::path(".");   // dernier recours : le dossier courant
}

std::string SaveManager::toText(const SaveData& data) {
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << "# Sauvegarde de Cesichi (modifiable à la main, à vos risques)\n";
    out << "version=1\n";
    out << "coins=" << data.coins << '\n';
    out << "decors=";
    for (std::size_t i = 0; i < data.ownedDecors.size(); ++i)
        out << (i ? "," : "") << data.ownedDecors[i];
    out << '\n';
    out << "decor=" << data.decor << '\n';
    out << "pet=" << (data.hasPet ? 1 : 0) << '\n';
    out << "species=" << data.species << '\n';
    out << "name=" << data.name << '\n';
    out << "hunger=" << data.hunger << '\n';
    out << "cleanliness=" << data.cleanliness << '\n';
    out << "happiness=" << data.happiness << '\n';
    out << "time=" << data.gameTime << '\n';
    out << "stage=" << static_cast<int>(data.stage) << '\n';
    out << "form=" << static_cast<int>(data.form) << '\n';
    return out.str();
}

SaveData SaveManager::fromText(const std::string& text) {
    SaveData data;
    std::istringstream in(text);
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();   // fichier passé par Windows
        const std::size_t equal = line.find('=');
        if (line.empty() || line[0] == '#' || equal == std::string::npos) continue;
        const std::string key = line.substr(0, equal);
        const std::string value = line.substr(equal + 1);

        if (key == "coins") parseNumber(value, data.coins);
        else if (key == "decor") data.decor = value;
        else if (key == "species") data.species = value;   // inconnue : l'espèce par défaut au chargement
        else if (key == "name") data.name = value.substr(0, 64);   // le reste est vérifié à l'écran
        else if (key == "hunger") parseNumber(value, data.hunger);
        else if (key == "cleanliness") parseNumber(value, data.cleanliness);
        else if (key == "happiness") parseNumber(value, data.happiness);
        else if (key == "time") parseNumber(value, data.gameTime);
        else if (key == "stage") parseEnum(value, data.stage, 3);
        else if (key == "form") parseEnum(value, data.form, 3);
        else if (key == "pet") data.hasPet = (value == "1");
        else if (key == "decors") {
            data.ownedDecors.clear();
            std::istringstream list(value);
            std::string id;
            while (std::getline(list, id, ','))
                if (!id.empty()) data.ownedDecors.push_back(id);
        }
    }
    return data;
}
