// Tests de la partie : actions, pièces, mini-jeux, évolution, agressivité, mort.
#include "check.hpp"
#include "model/GameSession.hpp"

namespace {
// Un mini-jeu déjà fini, au résultat choisi
class FinishedGame : public MiniGame {
public:
    FinishedGame(MiniGameResult r, float factor) : r(r), factor(factor) {}
    void update(float) override {}
    bool isOver() const override { return true; }
    MiniGameResult result() const override { return r; }
    float coinFactor() const override { return factor; }

private:
    MiniGameResult r;
    float factor;
};

GameSession started() {
    GameSession s;
    s.newGame("Patate");
    return s;
}
}  // namespace

void testSession(TestRunner& t) {
    t.run("pas de patate avant la première partie", [&] {
        GameSession s;
        CHECK(!s.hasPet());
        s.update(5.f);
        CHECK_NEAR(s.getAge(), 0.f);
    });

    t.run("nouvelle partie : 30 pièces, nom par défaut si vide", [&] {
        GameSession s;
        s.newGame("");
        CHECK(s.hasPet());
        CHECK(s.getCoins() == 30);
        CHECK(s.getCreature().getName() == "Cesichi");
    });

    t.run("nourrir coûte 5 pièces : faim +30, bonheur +4", [&] {
        GameSession s = started();
        s.update(20.f);   // faim 74, bonheur 76
        CHECK(s.feed());
        CHECK(s.getCoins() == 25);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Hunger), 100.f);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Happiness), 80.f);
    });

    t.run("nourrir sans assez de pièces : rien ne change", [&] {
        GameSession s = started();
        for (int i = 0; i < 6; ++i) s.feed();
        CHECK(s.getCoins() == 0);
        const float hunger = s.getCreature().getNeed(NeedKind::Hunger);
        CHECK(!s.feed());
        CHECK(s.getCoins() == 0);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Hunger), hunger);
    });

    t.run("nettoyer : propreté +35", [&] {
        GameSession s = started();
        s.update(100.f);   // propreté 50
        s.clean();
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Cleanliness), 85.f);
    });

    t.run("fin de mini-jeu : bonheur, fatigue et pièces x facteur", [&] {
        GameSession s = started();
        s.update(100.f);   // faim 30, propreté 50, bonheur 40
        CHECK(s.finishMiniGame(FinishedGame(MiniGameResult::Win, 1.f)) == 10);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Happiness), 75.f);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Hunger), 24.f);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Cleanliness), 42.f);
        CHECK(s.getCoins() == 40);
        CHECK(s.finishMiniGame(FinishedGame(MiniGameResult::Draw, 1.5f)) == 8);   // 7,5 arrondi
        CHECK(s.finishMiniGame(FinishedGame(MiniGameResult::Lose, 1.5f)) == 3);
    });

    t.run("clic : câlin, puis ignoré pendant 1,2 s", [&] {
        GameSession s = started();
        CHECK(s.poke() == PokeResult::Hug);
        CHECK(s.poke() == PokeResult::Ignored);
        s.update(1.3f);
        CHECK(s.poke() == PokeResult::Hug);
    });

    t.run("une patate affamée mord : bonheur -4, et prévient une seule fois", [&] {
        GameSession s = started();
        s.update(120.f);   // faim 19 : affamée (et elle évolue)
        auto events = s.takeEvents();
        int aggressive = 0;
        for (const GameEvent& e : events) aggressive += e.type == GameEvent::Type::BecameAggressive;
        CHECK(aggressive == 1);
        const float happiness = s.getCreature().getNeed(NeedKind::Happiness);
        CHECK(s.poke() == PokeResult::Bite);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Happiness), happiness - 4.f);
        s.update(0.1f);
        CHECK(s.takeEvents().empty());
    });

    t.run("évolution : pièces offertes selon la forme", [&] {
        GameSession s = started();
        s.update(120.f);   // faim 19, propreté 43, bonheur 31 : moyenne 31, forme défavorable
        auto events = s.takeEvents();
        CHECK(!events.empty());
        CHECK(events[0].type == GameEvent::Type::Evolved);
        CHECK(events[0].coins == 10);
        CHECK(s.getCreature().getStage() == EvolutionStage::Teen);
        CHECK(s.getCreature().getForm() == EvolutionForm::Unfavorable);
        CHECK(s.getCoins() == 40);
        CHECK_NEAR(*s.timeToEvolution(), 180.f);
    });

    t.run("mort quand les 3 besoins sont à 0 : pièces et décors gardés pour la suivante", [&] {
        GameSession s = started();
        bool died = false;
        for (int i = 0; i < 400 && s.hasPet(); ++i) {
            s.update(1.f);
            for (const GameEvent& e : s.takeEvents()) died |= e.type == GameEvent::Type::Died;
        }
        CHECK(died);
        CHECK(!s.hasPet());
        CHECK(s.getCreature().isDead());
        const int coins = s.getCoins();
        CHECK(!s.feed());
        s.adoptNewPet("Frite");
        CHECK(s.hasPet());
        CHECK(s.getCoins() == coins);
        CHECK_NEAR(s.getAge(), 0.f);
    });

    t.run("sauvegarde puis rechargement donnent la même partie", [&] {
        GameSession s = started();
        s.update(130.f);
        s.buy("night");   // pas assez de pièces : rien
        SaveData data = s.toSaveData();
        GameSession copy;
        copy.loadSaveData(data);
        CHECK(copy.hasPet());
        CHECK(copy.getCreature().getName() == "Patate");
        CHECK(copy.getCreature().getStage() == s.getCreature().getStage());
        CHECK_NEAR(copy.getAge(), s.getAge());
        CHECK_NEAR(copy.getCreature().getNeed(NeedKind::Hunger), s.getCreature().getNeed(NeedKind::Hunger));
        CHECK(copy.getCoins() == s.getCoins());
    });

    t.run("rechargement d'une patate morte : rien à continuer", [&] {
        SaveData data;
        data.hasPet = true;
        data.hunger = data.cleanliness = data.happiness = 0.f;
        data.coins = -20;
        GameSession s;
        s.loadSaveData(data);
        CHECK(!s.hasPet());
        CHECK(s.getCoins() == 0);
    });
}
