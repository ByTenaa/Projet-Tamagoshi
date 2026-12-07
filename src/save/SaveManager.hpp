// SaveManager : écrit et relit la partie dans « partie.sav » (texte clé=valeur), sans jamais planter.
#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "model/SaveData.hpp"

class SaveManager {
public:
    explicit SaveManager(std::filesystem::path folder = defaultFolder());

    bool save(const SaveData& data) const;     // écrit un .tmp puis le renomme ; false si échec
    std::optional<SaveData> load() const;      // vide s'il n'y a pas de fichier
    bool exists() const;
    std::filesystem::path getFile() const { return folder / cfg::SaveFileName; }

    // CESICHI_SAVE_DIR, sinon le dossier de données de l'utilisateur, selon le système
    static std::filesystem::path defaultFolder();

    // Conversion texte <-> données. Ligne illisible ou valeur absurde : on garde la valeur par défaut.
    static std::string toText(const SaveData& data);
    static SaveData fromText(const std::string& text);

private:
    std::filesystem::path folder;
};
