// Tests du temps de jeu et des évolutions.
#include <cassert>

#include "check.hpp"
#include "model/EvolutionManager.hpp"
#include "model/GameClock.hpp"

void testTime(TestRunner& t) {
    t.run("le temps de jeu suit le temps réel x vitesse", [&] {
        GameClock clock;
        CHECK_NEAR(clock.advance(0.5f), 0.5f);
        clock.setScale(20.f);
        CHECK_NEAR(clock.advance(0.5f), 10.f);
        CHECK_NEAR(clock.getGameTime(), 10.5f);
        clock.setGameTime(-5.f);
        CHECK_NEAR(clock.getGameTime(), 0.f);
    });

    t.run("forme selon la moyenne des besoins", [&] {
        Creature c;
        CHECK(EvolutionManager::chooseForm(c) == EvolutionForm::Favorable);   // 85
        c.setNeed(NeedKind::Hunger, 30.f);
        c.setNeed(NeedKind::Cleanliness, 30.f);
        c.setNeed(NeedKind::Happiness, 45.f);
        CHECK(EvolutionManager::chooseForm(c) == EvolutionForm::Neutral);     // 35
        c.setNeed(NeedKind::Happiness, 44.f);
        CHECK(EvolutionManager::chooseForm(c) == EvolutionForm::Unfavorable); // 34,67
        c.setNeed(NeedKind::Hunger, 65.f);
        c.setNeed(NeedKind::Cleanliness, 65.f);
        c.setNeed(NeedKind::Happiness, 65.f);
        CHECK(EvolutionManager::chooseForm(c) == EvolutionForm::Favorable);   // 65
    });

    t.run("bébé -> ado à 120 s, ado -> adulte à 300 s", [&] {
        EvolutionManager evo;
        Creature c;
        CHECK(!evo.update(c, 119.f));
        CHECK(evo.update(c, 120.f));
        CHECK(c.getStage() == EvolutionStage::Teen);
        CHECK(!evo.update(c, 200.f));
        CHECK(evo.update(c, 300.f));
        CHECK(c.getStage() == EvolutionStage::Adult);
        CHECK(!evo.update(c, 9999.f));
    });

    t.run("une seule évolution par mise à jour", [&] {
        EvolutionManager evo;
        Creature c;
        CHECK(evo.update(c, 500.f));
        CHECK(c.getStage() == EvolutionStage::Teen);
        CHECK(evo.update(c, 500.f));
        CHECK(c.getStage() == EvolutionStage::Adult);
    });

    t.run("temps restant avant l'évolution", [&] {
        EvolutionManager evo;
        Creature c;
        CHECK_NEAR(*evo.timeUntilNext(c, 20.f), 100.f);
        evo.force(c);
        CHECK_NEAR(*evo.timeUntilNext(c, 20.f), 280.f);
        evo.force(c);
        CHECK(!evo.timeUntilNext(c, 20.f).has_value());
        CHECK(!evo.force(c));
    });

    t.run("évolution forcée puis échéance suivante sans double évolution", [&] {
        EvolutionManager evo;
        Creature c;
        evo.force(c);                  // ado à 10 s
        CHECK(!evo.update(c, 130.f));  // l'échéance de 120 s est déjà passée pour un ado
        CHECK(c.getStage() == EvolutionStage::Teen);
    });

    t.run("forme : limites exactes de 65 et 35", [&] {
        Creature c;
        const auto allNeeds = [&c](float value) {   // les 3 jauges à la même valeur : la moyenne vaut value
            c.setNeed(NeedKind::Hunger, value);
            c.setNeed(NeedKind::Cleanliness, value);
            c.setNeed(NeedKind::Happiness, value);
        };
        allNeeds(65.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Favorable);     // 65 : favorable (>= 65)
        allNeeds(64.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Neutral);       // 64 : neutre
        allNeeds(35.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Neutral);       // 35 : encore neutre
        allNeeds(34.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Unfavorable);   // 34 : défavorable (< 35)
        allNeeds(0.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Unfavorable);
        allNeeds(100.f);
        assert(EvolutionManager::chooseForm(c) == EvolutionForm::Favorable);
    });
}
