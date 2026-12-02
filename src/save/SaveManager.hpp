// Lit et écrit les fichiers de sauvegarde sur le disque (le contenu vient de SaveData / Settings).
//   Windows : %APPDATA%\Cesichi        macOS : ~/Library/Application Support/Cesichi
//   Linux   : ~/.local/share/Cesichi   (ou $XDG_DATA_HOME/Cesichi)
// La variable d'environnement CESICHI_SAVE_DIR remplace ce dossier (utile pour les tests).
#pragma once

#include <filesystem>
#include <string>

#include "save/SaveData.hpp"
#include "save/Settings.hpp"

class SaveManager {
public:
    explicit SaveManager(std::filesystem::path directory = defaultDirectory());

    static std::filesystem::path defaultDirectory();
    const std::filesystem::path& getDirectory() const { return directory; }

    bool saveExists() const;
    bool save(const SaveData& data) const;          // false si le disque refuse l'écriture
    bool load(SaveData& data) const;                // false si pas de sauvegarde ou fichier invalide
    bool erase() const;                             // efface la partie (les paramètres restent)

    Settings loadSettings() const;                  // valeurs par défaut si le fichier n'existe pas
    bool saveSettings(const Settings& settings) const;

private:
    bool writeFile(const std::filesystem::path& path, const std::string& text) const;
    static bool readFile(const std::filesystem::path& path, std::string& text);

    std::filesystem::path directory;
};
