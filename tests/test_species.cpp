// Tests des espèces : catalogue, besoins propres à chaque espèce, accords, sauvegarde et mode démo.
#include "check.hpp"
#include "model/DemoMode.hpp"
#include "model/GameSession.hpp"
#include "model/Species.hpp"
#include "save/SaveManager.hpp"

namespace {
// Une espèce inventée pour les tests (elle n'est pas dans le catalogue de Config.hpp)
const Species Turnip{"turnip", "navet", false, 1.f, 2.f, 3.f, "Pour les tests."};
}  // namespace

void testSpecies(TestRunner& t) {
    t.run("catalogue : la première espèce est celle par défaut", [&] {
        CHECK(species::count() >= 1);
        CHECK(&species::at(0) == &cfg::AllSpecies[0]);
        CHECK(&species::at(999) == &species::at(0));
        CHECK(&species::byId("inconnue") == &species::at(0));
        CHECK(&species::byId(species::at(0).id) == &species::at(0));
        CHECK(&Creature().getSpecies() == &species::at(0));
    });

    t.run("chaque espèce a ses propres vitesses de besoins", [&] {
        Creature c("Navette", Turnip);
        c.update(10.f);
        CHECK_NEAR(c.getNeed(NeedKind::Hunger), 85.f - 10.f);
        CHECK_NEAR(c.getNeed(NeedKind::Cleanliness), 85.f - 20.f);
        CHECK_NEAR(c.getNeed(NeedKind::Happiness), 85.f - 30.f);
        CHECK(std::string(c.getSpecies().id) == "turnip");
    });

    t.run("accords : il / elle, né / née, majuscule accentuée", [&] {
        CHECK(std::string(species::pronoun(Turnip)) == "il");
        CHECK(std::string(species::agree(Turnip, "né", "née")) == "né");
        CHECK(std::string(species::pronoun(species::byId("potato"))) == "elle");
        CHECK(species::capitalized("patate") == "Patate");
        CHECK(species::capitalized("écureuil") == "Écureuil");
        CHECK(species::capitalized("").empty());
    });

    t.run("nouvelle partie, adoption et démo gardent l'espèce choisie", [&] {
        GameSession s;
        s.newGame("Bob", Turnip);
        CHECK(&s.getCreature().getSpecies() == &Turnip);
        DemoMode demo;
        demo.reset(s);
        CHECK(&s.getCreature().getSpecies() == &Turnip);
        s.adoptNewPet("Rosa");
        CHECK(&s.getCreature().getSpecies() == &species::at(0));
    });

    t.run("sauvegarde : l'espèce est écrite ; inconnue ou absente -> espèce par défaut", [&] {
        GameSession s;
        s.newGame("Bob", species::at(0));
        const SaveData data = s.toSaveData();
        CHECK(data.species == species::at(0).id);
        CHECK(SaveManager::fromText(SaveManager::toText(data)).species == data.species);

        SaveData unknown = data;
        unknown.species = "dragon";
        GameSession loaded;
        loaded.loadSaveData(unknown);
        CHECK(&loaded.getCreature().getSpecies() == &species::at(0));
        CHECK(SaveManager::fromText("coins=5\n").species == species::at(0).id);   // ancienne sauvegarde
    });
}
