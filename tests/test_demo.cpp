// Tests du mode démo : vitesse, temps, jauges, évolution forcée, immortalité.
#include "check.hpp"
#include "model/DemoMode.hpp"

void testDemo(TestRunner& t) {
    t.run("vitesse : x1 -> x5 -> x20 -> x100 -> x1", [&] {
        GameSession s;
        s.newGame("Démo");
        DemoMode demo;
        demo.toggle(s);
        demo.speedUp(s);
        CHECK_NEAR(s.getTimeScale(), 5.f);
        demo.speedUp(s);
        demo.speedUp(s);
        CHECK_NEAR(s.getTimeScale(), 100.f);
        demo.speedUp(s);
        CHECK_NEAR(s.getTimeScale(), 1.f);
        demo.speedUp(s);
        demo.toggle(s);   // en sortant : retour à x1
        CHECK(!demo.isActive());
        CHECK_NEAR(s.getTimeScale(), 1.f);
    });

    t.run("décaler le temps : l'âge suit, jamais négatif, l'évolution suit", [&] {
        GameSession s;
        s.newGame("Démo");
        DemoMode demo;
        demo.shiftTime(s, -60.f);
        CHECK_NEAR(s.getAge(), 0.f);
        demo.shiftTime(s, 60.f);
        demo.shiftTime(s, 60.f);
        CHECK_NEAR(s.getAge(), 120.f);
        s.update(0.01f);
        CHECK(s.getCreature().getStage() == EvolutionStage::Teen);
        demo.shiftTime(s, -120.f);   // revenir en arrière n'annule pas l'évolution
        s.update(0.01f);
        CHECK(s.getCreature().getStage() == EvolutionStage::Teen);
    });

    t.run("jauges : +/-10, toutes à une valeur", [&] {
        GameSession s;
        s.newGame("Démo");
        DemoMode demo;
        demo.changeNeed(s, NeedKind::Cleanliness, -10.f);
        CHECK_NEAR(s.getCreature().getNeed(NeedKind::Cleanliness), 75.f);
        demo.setAllNeeds(s, 10.f);
        CHECK(s.getCreature().hasState(CreatureState::Dying));
    });

    t.run("évolution forcée : pièces et évènement", [&] {
        GameSession s;
        s.newGame("Démo");
        DemoMode demo;
        demo.forceEvolution(s);
        CHECK(s.getCreature().getStage() == EvolutionStage::Teen);
        CHECK(s.getCoins() == 70);
        CHECK(s.takeEvents().size() == 1);
        demo.forceEvolution(s);
        demo.forceEvolution(s);   // déjà adulte : rien
        CHECK(s.getCoins() == 110);
    });

    t.run("en mode démo la patate ne meurt pas ; en sortant, si", [&] {
        GameSession s;
        s.newGame("Démo");
        DemoMode demo;
        demo.toggle(s);
        demo.setAllNeeds(s, 0.f);
        s.update(1.f);
        CHECK(s.hasPet());
        demo.toggle(s);
        s.update(0.1f);
        CHECK(!s.hasPet());
    });

    t.run("recommencer : même nom, pièces gardées ; pièces jamais négatives", [&] {
        GameSession s;
        s.newGame("Rosa");
        DemoMode demo;
        demo.addCoins(s, 100);
        demo.shiftTime(s, 200.f);
        demo.reset(s);
        CHECK(s.getCreature().getName() == "Rosa");
        CHECK(s.getCoins() == 130);
        CHECK_NEAR(s.getAge(), 0.f);
        demo.addCoins(s, -500);
        CHECK(s.getCoins() == 0);
    });
}
