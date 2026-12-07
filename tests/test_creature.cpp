// Tests des besoins, des états et de la patate.
#include "check.hpp"
#include "model/Creature.hpp"
#include "model/StateResolver.hpp"

namespace {
bool contains(const std::vector<CreatureState>& states, CreatureState s) {
    for (CreatureState x : states)
        if (x == s) return true;
    return false;
}
}  // namespace

void testCreature(TestRunner& t) {
    t.run("un besoin reste entre 0 et 100", [&] {
        Need need(1.f, 50.f);
        need.change(80.f);
        CHECK_NEAR(need.getValue(), 100.f);
        need.change(-250.f);
        CHECK_NEAR(need.getValue(), 0.f);
        need.setValue(-3.f);
        CHECK_NEAR(need.getValue(), 0.f);
    });

    t.run("un besoin baisse selon le temps de jeu", [&] {
        Need need(0.5f, 50.f);
        need.decay(10.f);
        CHECK_NEAR(need.getValue(), 45.f);
    });

    t.run("seuils presque plein (>= 80) et presque vide (<= 20)", [&] {
        CHECK(Need(0.f, 80.f).isAlmostFull());
        CHECK(!Need(0.f, 79.9f).isAlmostFull());
        CHECK(Need(0.f, 20.f).isAlmostEmpty());
        CHECK(!Need(0.f, 20.1f).isAlmostEmpty());
    });

    t.run("états simples", [&] {
        auto s = StateResolver::resolve(90.f, 50.f, 10.f);
        CHECK(contains(s, CreatureState::Full));
        CHECK(contains(s, CreatureState::Sad));
        CHECK(!contains(s, CreatureState::Clean));
        CHECK(!contains(s, CreatureState::Sick));
    });

    t.run("en pleine forme : les 3 besoins >= 80", [&] {
        CHECK(contains(StateResolver::resolve(80.f, 85.f, 100.f), CreatureState::Thriving));
        CHECK(!contains(StateResolver::resolve(80.f, 79.f, 100.f), CreatureState::Thriving));
    });

    t.run("malade : exactement 2 besoins <= 20 ; moribonde : les 3", [&] {
        CHECK(contains(StateResolver::resolve(10.f, 20.f, 50.f), CreatureState::Sick));
        CHECK(!contains(StateResolver::resolve(10.f, 50.f, 50.f), CreatureState::Sick));
        auto dying = StateResolver::resolve(5.f, 5.f, 5.f);
        CHECK(contains(dying, CreatureState::Dying));
        CHECK(!contains(dying, CreatureState::Sick));
    });

    t.run("une nouvelle patate démarre à 85 partout, bébé neutre", [&] {
        Creature c("Patate");
        CHECK(c.getName() == "Patate");
        CHECK_NEAR(c.getNeed(NeedKind::Hunger), 85.f);
        CHECK(c.getStage() == EvolutionStage::Baby);
        CHECK(c.getForm() == EvolutionForm::Neutral);
        CHECK(c.hasState(CreatureState::Thriving));
    });

    t.run("la patate perd ses besoins à des vitesses différentes", [&] {
        Creature c;
        c.update(10.f);
        CHECK_NEAR(c.getNeed(NeedKind::Hunger), 85.f - 5.5f);
        CHECK_NEAR(c.getNeed(NeedKind::Cleanliness), 85.f - 3.5f);
        CHECK_NEAR(c.getNeed(NeedKind::Happiness), 85.f - 4.5f);
    });

    t.run("état dominant : moribonde > malade > besoin le plus bas > états positifs", [&] {
        Creature c;
        c.setNeed(NeedKind::Hunger, 15.f);
        c.setNeed(NeedKind::Happiness, 18.f);
        CHECK(c.dominantState() == CreatureState::Sick);
        c.setNeed(NeedKind::Happiness, 50.f);
        CHECK(c.dominantState() == CreatureState::Hungry);
        c.setNeed(NeedKind::Cleanliness, 5.f);
        c.setNeed(NeedKind::Hunger, 50.f);
        CHECK(c.dominantState() == CreatureState::Dirty);
        c.setNeed(NeedKind::Hunger, 1.f);
        c.setNeed(NeedKind::Happiness, 1.f);
        CHECK(c.dominantState() == CreatureState::Dying);
        Creature fresh;
        CHECK(fresh.dominantState() == CreatureState::Thriving);
        fresh.setNeed(NeedKind::Hunger, 50.f);
        CHECK(fresh.dominantState() == CreatureState::Happy);
    });

    t.run("agressive : affamée mais pas malade ni moribonde", [&] {
        Creature c;
        c.setNeed(NeedKind::Hunger, 10.f);
        CHECK(c.isAggressive());
        c.setNeed(NeedKind::Cleanliness, 10.f);
        CHECK(!c.isAggressive());   // malade
        c.setNeed(NeedKind::Cleanliness, 60.f);
        c.setNeed(NeedKind::Hunger, 30.f);
        CHECK(!c.isAggressive());
    });

    t.run("morte seulement quand les 3 besoins sont à 0", [&] {
        Creature c;
        c.setNeed(NeedKind::Hunger, 0.f);
        c.setNeed(NeedKind::Cleanliness, 0.f);
        c.setNeed(NeedKind::Happiness, 0.1f);
        CHECK(!c.isDead());
        c.update(1.f);
        CHECK(c.isDead());
    });
}
