// Tests de la sauvegarde : aller-retour, fichier abîmé, écriture sur le disque.
#include "check.hpp"
#include "save/SaveManager.hpp"

#include <fstream>

namespace fs = std::filesystem;

void testSave(TestRunner& t) {
    t.run("texte : aller-retour fidèle", [&] {
        SaveData data;
        data.coins = 123;
        data.ownedDecors = {"meadow", "snow"};
        data.decor = "snow";
        data.hasPet = true;
        data.name = "Patatée";
        data.hunger = 12.5f;
        data.cleanliness = 99.f;
        data.happiness = 0.25f;
        data.gameTime = 301.75f;
        data.stage = EvolutionStage::Adult;
        data.form = EvolutionForm::Unfavorable;
        SaveData back = SaveManager::fromText(SaveManager::toText(data));
        CHECK(back.coins == 123);
        CHECK(back.ownedDecors == data.ownedDecors);
        CHECK(back.decor == "snow");
        CHECK(back.hasPet);
        CHECK(back.name == "Patatée");
        CHECK_NEAR(back.hunger, 12.5f);
        CHECK_NEAR(back.happiness, 0.25f);
        CHECK_NEAR(back.gameTime, 301.75f);
        CHECK(back.stage == EvolutionStage::Adult);
        CHECK(back.form == EvolutionForm::Unfavorable);
    });

    t.run("fichier abîmé : valeurs par défaut pour ce qui est illisible", [&] {
        SaveData back = SaveManager::fromText("n'importe quoi\ncoins=abc\nstage=7\nhunger=nan\r\nname=Bob\r\n");
        CHECK(back.coins == 30);
        CHECK(back.stage == EvolutionStage::Baby);
        CHECK_NEAR(back.hunger, 85.f);
        CHECK(back.name == "Bob");
        CHECK(!back.hasPet);
    });

    t.run("disque : écrire puis relire, sans laisser de .tmp", [&] {
        const fs::path folder = fs::temp_directory_path() / "cesichi_tests";
        fs::remove_all(folder);
        SaveManager saves(folder / "sous-dossier");
        CHECK(!saves.exists());
        CHECK(!saves.load().has_value());
        SaveData data;
        data.coins = 77;
        CHECK(saves.save(data));
        data.coins = 78;
        CHECK(saves.save(data));   // on écrase la précédente
        CHECK(saves.exists());
        CHECK(saves.load()->coins == 78);
        fs::path temporary = saves.getFile();
        temporary += ".tmp";
        CHECK(!fs::exists(temporary));
        fs::remove_all(folder);
    });
}
