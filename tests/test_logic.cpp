// ============================================================================
//  Tests de la LOGIQUE du jeu (sans fenêtre, sans image) :
//  besoins, états, horloge, évolution, actions, mode démo, chifoumi.
//  Lancer :  ctest --test-dir build --output-on-failure     (ou ./cesichi_tests)
// ============================================================================
#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

#include "actions/ActionController.hpp"
#include "actions/CatchGame.hpp"
#include "actions/EchoGame.hpp"
#include "actions/MemoryGame.hpp"
#include "actions/RockPaperScissors.hpp"
#include "demo/DemoMode.hpp"
#include "economy/Wallet.hpp"
#include "model/Creature.hpp"
#include "model/StateResolver.hpp"
#include "save/SaveManager.hpp"
#include "shop/ActiveBoosts.hpp"
#include "shop/Catalog.hpp"
#include "shop/Inventory.hpp"
#include "shop/Shop.hpp"
#include "time/EvolutionManager.hpp"
#include "time/GameClock.hpp"
#include "ui/Menu.hpp"
#include "ui/MenuScreens.hpp"
#include "ui/Resources.hpp"
#include "ui/ShopScreen.hpp"

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        ++checks;                                                                     \
        if (!(cond)) {                                                                \
            ++failures;                                                               \
            std::cout << "  ECHEC  " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                             \
    } while (0)

static bool near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) < eps; }

// Crée une créature avec des jauges précises (faim, propreté, bonheur).
static Creature make(float h, float c, float hp) {
    Creature cr("Test");
    cr.getHunger().setValue(h);
    cr.getCleanliness().setValue(c);
    cr.getHappiness().setValue(hp);
    cr.update(0.f);   // recalcule les états sans faire passer le temps
    return cr;
}

static bool has(const Creature& c, CreatureState s) { return c.hasState(s); }

static sf::Event key(sf::Keyboard::Key k, bool shift = false) {
    sf::Event e;
    e.type = sf::Event::KeyPressed;
    e.key.code = k;
    e.key.shift = shift;
    e.key.alt = e.key.control = e.key.system = false;
    return e;
}

static sf::Event mouseClick(int x, int y) {
    sf::Event e;
    e.type = sf::Event::MouseButtonPressed;
    e.mouseButton.button = sf::Mouse::Left;
    e.mouseButton.x = x;
    e.mouseButton.y = y;
    return e;
}

static sf::Event mouseMove(int x, int y) {
    sf::Event e;
    e.type = sf::Event::MouseMoved;
    e.mouseMove.x = x;
    e.mouseMove.y = y;
    return e;
}

// ----------------------------------------------------------------------------------------------

static void testNeed() {
    std::cout << "Need\n";
    Need n("Faim", 2.f, 50.f);
    CHECK(near(n.getValue(), 50.f));
    n.update(5.f);                       // 50 - 2*5
    CHECK(near(n.getValue(), 40.f));
    n.increase(100.f);
    CHECK(near(n.getValue(), 100.f));    // plafonné
    n.decrease(500.f);
    CHECK(near(n.getValue(), 0.f));      // plancher
    n.setValue(-3.f);
    CHECK(near(n.getValue(), 0.f));
    n.setValue(250.f);
    CHECK(near(n.getValue(), 100.f));
    n.setValue(25.f);
    CHECK(near(n.getRatio(), 0.25f));

    // seuils : >= 80 presque pleine, <= 20 presque vide
    n.setValue(80.f);  CHECK(n.isAlmostFull());   CHECK(!n.isAlmostEmpty());
    n.setValue(79.9f); CHECK(!n.isAlmostFull());
    n.setValue(20.f);  CHECK(n.isAlmostEmpty());  CHECK(!n.isAlmostFull());
    n.setValue(20.1f); CHECK(!n.isAlmostEmpty());
    n.setValue(50.f);  CHECK(!n.isAlmostFull());  CHECK(!n.isAlmostEmpty());
}

static void testStates() {
    std::cout << "StateResolver (énoncé §7)\n";
    {   // 3 jauges pleines -> les 3 états simples + En pleine forme
        Creature c = make(100, 100, 100);
        CHECK(has(c, CreatureState::Full) && has(c, CreatureState::Clean) && has(c, CreatureState::Happy));
        CHECK(has(c, CreatureState::Thriving));
        CHECK(c.getStates().size() == 4);
    }
    {   // pile 80 -> pleine
        Creature c = make(80, 80, 80);
        CHECK(has(c, CreatureState::Thriving));
    }
    {   // 79 -> plus en pleine forme
        Creature c = make(79, 100, 100);
        CHECK(!has(c, CreatureState::Thriving));
        CHECK(!has(c, CreatureState::Full));
        CHECK(has(c, CreatureState::Clean) && has(c, CreatureState::Happy));
    }
    {   // Les états se cumulent : Repus ET Sale
        Creature c = make(90, 10, 50);
        CHECK(has(c, CreatureState::Full) && has(c, CreatureState::Dirty));
        CHECK(!has(c, CreatureState::Sick) && !has(c, CreatureState::Dying));
        CHECK(c.getStates().size() == 2);
    }
    {   // Entre 20 et 80 : aucun état
        Creature c = make(50, 50, 50);
        CHECK(c.getStates().empty());
    }
    {   // exactement 2 jauges <= 20 : Malade
        Creature c = make(10, 15, 60);
        CHECK(has(c, CreatureState::Sick));
        CHECK(has(c, CreatureState::Hungry) && has(c, CreatureState::Dirty));
        CHECK(!has(c, CreatureState::Dying) && !has(c, CreatureState::Sad));
    }
    {   // 1 seule jauge basse : pas malade
        Creature c = make(10, 60, 60);
        CHECK(has(c, CreatureState::Hungry) && !has(c, CreatureState::Sick));
    }
    {   // 3 jauges <= 20 : Moribonde (et pas Malade)
        Creature c = make(20, 5, 0);
        CHECK(has(c, CreatureState::Dying));
        CHECK(!has(c, CreatureState::Sick));
        CHECK(has(c, CreatureState::Hungry) && has(c, CreatureState::Dirty) && has(c, CreatureState::Sad));
    }
    {   // Triste / Heureuse
        CHECK(has(make(50, 50, 10), CreatureState::Sad));
        CHECK(has(make(50, 50, 95), CreatureState::Happy));
    }
}

static void testClock() {
    std::cout << "GameClock\n";
    GameClock clk;
    CHECK(near(clk.update(0.5f), 0.5f));
    CHECK(near(clk.getGameTime(), 0.5f));
    clk.setTimeScale(20.f);
    CHECK(near(clk.update(0.5f), 10.f));
    CHECK(near(clk.getGameTime(), 10.5f));
    clk.setGameTime(100.f);
    CHECK(near(clk.getGameTime(), 100.f));
    clk.setGameTime(-5.f);
    CHECK(near(clk.getGameTime(), 0.f));
}

static void testCreatureActions() {
    std::cout << "Creature : actions\n";
    {
        Creature c("T");
        c.getHunger().setValue(40);
        const float happy = c.getHappiness().getValue();
        c.feed();
        CHECK(near(c.getHunger().getValue(), 40 + cfg::FeedHungerGain));
        CHECK(c.getHappiness().getValue() > happy);
    }
    {
        Creature c("T");
        c.getCleanliness().setValue(30);
        c.clean();
        CHECK(near(c.getCleanliness().getValue(), 30 + cfg::CleanCleanlinessGain));
    }
    {
        Creature w("W"), d("D"), l("L");
        for (Creature* c : {&w, &d, &l}) c->getHappiness().setValue(20);
        w.play(MiniGameResult::Win);
        d.play(MiniGameResult::Draw);
        l.play(MiniGameResult::Lose);
        CHECK(w.getHappiness().getValue() > d.getHappiness().getValue());
        CHECK(d.getHappiness().getValue() > l.getHappiness().getValue());
        CHECK(l.getHappiness().getValue() > 20.f);
        CHECK(near(w.getHappiness().getValue(), 20 + cfg::PlayHappinessWin));
    }
    {   // le temps qui passe fait baisser les besoins et vieillir
        Creature c("T");
        const float h = c.getHunger().getValue();
        c.update(10.f);
        CHECK(near(c.getHunger().getValue(), h - cfg::HungerDecayPerSecond * 10.f));
        CHECK(near(c.getAge(), 10.f));
    }
    {   // mort : seulement si les 3 jauges sont à 0
        CHECK(!make(0, 0, 1).isDead());
        CHECK(make(0, 0, 0).isDead());
    }
}

static void testEvolution() {
    std::cout << "EvolutionManager (énoncé §8)\n";
    EvolutionManager m;
    // Seuils : score >= 65 favorable ; < 35 défavorable ; sinon neutre
    CHECK(m.determineForm(make(100, 100, 100)) == EvolutionForm::Favorable);
    CHECK(m.determineForm(make(65, 65, 65)) == EvolutionForm::Favorable);
    CHECK(m.determineForm(make(64, 65, 65)) == EvolutionForm::Neutral);
    CHECK(m.determineForm(make(50, 50, 50)) == EvolutionForm::Neutral);
    CHECK(m.determineForm(make(35, 35, 35)) == EvolutionForm::Neutral);
    CHECK(m.determineForm(make(34, 35, 35)) == EvolutionForm::Unfavorable);
    CHECK(m.determineForm(make(0, 0, 0)) == EvolutionForm::Unfavorable);
    CHECK(near(EvolutionManager::computeScore(make(90, 60, 30)), 60.f));

    // Avant l'échéance : rien ne se passe
    {
        EvolutionManager mgr({100.f, 200.f});
        Creature c = make(100, 100, 100);
        mgr.update(c, 99.9f);
        CHECK(c.getStage() == EvolutionStage::Baby);
        // Échéance 1 : forme FAVORABLE car besoins élevés à cet instant
        mgr.update(c, 100.f);
        CHECK(c.getStage() == EvolutionStage::Teen);
        CHECK(c.getForm() == EvolutionForm::Favorable);
        // Pas de 2e évolution tant que la 2e échéance n'est pas atteinte
        mgr.update(c, 150.f);
        CHECK(c.getStage() == EvolutionStage::Teen);
        // Entre-temps on néglige : à l'échéance 2 la forme est DÉFAVORABLE (la forme dépend de cet instant)
        c.getHunger().setValue(0); c.getCleanliness().setValue(5); c.getHappiness().setValue(10);
        mgr.update(c, 200.f);
        CHECK(c.getStage() == EvolutionStage::Adult);
        CHECK(c.getForm() == EvolutionForm::Unfavorable);
        // Forme finale : plus rien ne change
        c.getHunger().setValue(100); c.getCleanliness().setValue(100); c.getHappiness().setValue(100);
        mgr.update(c, 10000.f);
        CHECK(c.getStage() == EvolutionStage::Adult);
        CHECK(c.getForm() == EvolutionForm::Unfavorable);
        CHECK(!mgr.hasNextDeadline());
    }
    // Évolution neutre
    {
        EvolutionManager mgr({10.f, 20.f});
        Creature c = make(50, 60, 40);
        mgr.update(c, 10.f);
        CHECK(c.getForm() == EvolutionForm::Neutral);
    }
    // Un grand saut de temps n'enchaîne qu'UNE évolution par appel
    {
        EvolutionManager mgr({10.f, 20.f});
        Creature c = make(100, 100, 100);
        mgr.update(c, 999.f);
        CHECK(c.getStage() == EvolutionStage::Teen);
        mgr.update(c, 999.f);
        CHECK(c.getStage() == EvolutionStage::Adult);
    }
    // Évolution forcée (mode démo) puis reset
    {
        EvolutionManager mgr({10.f, 20.f});
        Creature c = make(100, 100, 100);
        mgr.forceEvolution(c);
        CHECK(c.getStage() == EvolutionStage::Teen && c.getForm() == EvolutionForm::Favorable);
        CHECK(near(mgr.getNextDeadline(), 20.f));        // l'échéance 1 est consommée
        mgr.forceEvolution(c);
        CHECK(c.getStage() == EvolutionStage::Adult);
        mgr.forceEvolution(c);                           // déjà adulte : sans effet
        CHECK(c.getStage() == EvolutionStage::Adult);
        mgr.reset();
        CHECK(mgr.hasNextDeadline() && near(mgr.getNextDeadline(), 10.f));
    }
    // Scénario complet avec les vraies valeurs de Config.hpp : une créature NÉGLIGÉE évolue mal,
    // une créature BIEN SOIGNÉE évolue bien.
    {
        Creature neglected("N"), cared("C");
        GameClock clk;
        EvolutionManager a({cfg::EvolutionDeadlines[0]}), b({cfg::EvolutionDeadlines[0]});
        const float step = 1.f;
        while (clk.getGameTime() < cfg::EvolutionDeadlines[0] + 1.f) {
            clk.update(step);
            neglected.update(step);
            cared.update(step);
            if (static_cast<int>(clk.getGameTime()) % 20 == 0) { cared.feed(); cared.clean(); cared.getHappiness().increase(40); }
            a.update(neglected, clk.getGameTime());
            b.update(cared, clk.getGameTime());
        }
        CHECK(neglected.getStage() == EvolutionStage::Teen && neglected.getForm() == EvolutionForm::Unfavorable);
        CHECK(cared.getStage() == EvolutionStage::Teen && cared.getForm() == EvolutionForm::Favorable);
    }
}

static void testDemo() {
    std::cout << "DemoMode (énoncé §9)\n";
    DemoMode demo;
    GameClock clk;
    Creature c("D");
    EvolutionManager mgr;

    CHECK(!demo.isActive());
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr);          // inactif : ignoré
    CHECK(near(clk.getTimeScale(), 1.f));

    demo.handleEvent(key(sf::Keyboard::F1), clk, c, mgr);
    CHECK(demo.isActive());
    // Accélérer le temps : 1 -> 5 -> 20 -> 100 -> 1
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr); CHECK(near(clk.getTimeScale(), 5.f));
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr); CHECK(near(clk.getTimeScale(), 20.f));
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr); CHECK(near(clk.getTimeScale(), 100.f));
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr); CHECK(near(clk.getTimeScale(), 1.f));

    // Modifier le temps à la main (l'âge suit)
    demo.handleEvent(key(sf::Keyboard::Up), clk, c, mgr);
    CHECK(near(clk.getGameTime(), 60.f) && near(c.getAge(), 60.f));
    demo.handleEvent(key(sf::Keyboard::Right), clk, c, mgr);
    CHECK(near(clk.getGameTime(), 70.f) && near(c.getAge(), 70.f));
    demo.handleEvent(key(sf::Keyboard::Down), clk, c, mgr);
    demo.handleEvent(key(sf::Keyboard::Down), clk, c, mgr);       // ne descend pas sous 0
    CHECK(near(clk.getGameTime(), 0.f));

    // Modifier les besoins
    c.getHunger().setValue(50);
    demo.handleEvent(key(sf::Keyboard::F), clk, c, mgr);
    CHECK(near(c.getHunger().getValue(), 60.f));
    demo.handleEvent(key(sf::Keyboard::F, true), clk, c, mgr);
    demo.handleEvent(key(sf::Keyboard::F, true), clk, c, mgr);
    CHECK(near(c.getHunger().getValue(), 40.f));
    demo.handleEvent(key(sf::Keyboard::C), clk, c, mgr);          // critique : tout à 10
    CHECK(near(c.getHunger().getValue(), 10.f) && near(c.getCleanliness().getValue(), 10.f) && near(c.getHappiness().getValue(), 10.f));
    demo.handleEvent(key(sf::Keyboard::I), clk, c, mgr);          // idéal : tout à 100
    CHECK(near(c.getHappiness().getValue(), 100.f));

    // Forcer une évolution (favorable car tout à 100), puis réinitialiser
    demo.handleEvent(key(sf::Keyboard::E), clk, c, mgr);
    CHECK(c.getStage() == EvolutionStage::Teen && c.getForm() == EvolutionForm::Favorable);
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr);
    demo.handleEvent(key(sf::Keyboard::R), clk, c, mgr);
    CHECK(c.getStage() == EvolutionStage::Baby && near(clk.getTimeScale(), 1.f) && near(clk.getGameTime(), 0.f));
    CHECK(near(c.getHunger().getValue(), cfg::InitialNeed));
    CHECK(near(mgr.getNextDeadline(), cfg::EvolutionDeadlines[0]));
    CHECK(c.getName() == "D");

    // Quitter la démo remet la vitesse normale
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr);
    CHECK(near(clk.getTimeScale(), 5.f));
    demo.handleEvent(key(sf::Keyboard::Tab), clk, c, mgr);
    CHECK(!demo.isActive() && near(clk.getTimeScale(), 1.f));
}

static void testRockPaperScissors() {
    std::cout << "Chifoumi (énoncé §6)\n";
    using C = Choice;
    CHECK(RockPaperScissors::compare(C::Rock, C::Scissors) == 1);
    CHECK(RockPaperScissors::compare(C::Scissors, C::Paper) == 1);
    CHECK(RockPaperScissors::compare(C::Paper, C::Rock) == 1);
    CHECK(RockPaperScissors::compare(C::Scissors, C::Rock) == -1);
    CHECK(RockPaperScissors::compare(C::Paper, C::Scissors) == -1);
    CHECK(RockPaperScissors::compare(C::Rock, C::Paper) == -1);
    CHECK(RockPaperScissors::compare(C::Rock, C::Rock) == 0);
    CHECK(RockPaperScissors::compare(C::Paper, C::Paper) == 0);
    CHECK(RockPaperScissors::compare(C::Scissors, C::Scissors) == 0);

    // Plusieurs parties complètes simulées, avec des graines différentes
    int wins = 0, draws = 0, losses = 0;
    for (unsigned seed = 1; seed <= 200; ++seed) {
        RockPaperScissors g(seed);
        CHECK(!g.isFinished());
        for (int r = 1; r <= RockPaperScissors::TotalRounds; ++r) {
            CHECK(g.getRound() == r);
            g.handleEvent(key(sf::Keyboard::P));     // le joueur joue "pierre"
            g.update(2.0f);                          // laisse passer la révélation
        }
        CHECK(!g.isFinished());                      // il faut encore valider l'écran final
        g.handleEvent(key(sf::Keyboard::Enter));
        CHECK(g.isFinished());
        const int p = g.getPlayerScore(), a = g.getAiScore();
        CHECK(p + a <= RockPaperScissors::TotalRounds);
        MiniGameResult expected = p > a ? MiniGameResult::Win : p < a ? MiniGameResult::Lose : MiniGameResult::Draw;
        CHECK(g.getResult() == expected);
        if (g.getResult() == MiniGameResult::Win) ++wins;
        else if (g.getResult() == MiniGameResult::Draw) ++draws;
        else ++losses;
    }
    CHECK(wins > 0 && draws > 0 && losses > 0);       // les 3 issues se produisent bien

    // Pendant la révélation, un clic ne doit pas jouer une manche de plus
    RockPaperScissors g(7);
    g.handleEvent(key(sf::Keyboard::F));
    g.handleEvent(key(sf::Keyboard::C));
    CHECK(g.getRound() == 1);
    g.update(0.2f);
    CHECK(g.getRound() == 1);

    // Intégration : ActionController -> bonheur
    ActionController ac;
    Creature c("A");
    c.getHappiness().setValue(10);
    auto mg = ac.startPlay();
    CHECK(mg != nullptr);
    ac.endPlay(c, MiniGameResult::Win);
    CHECK(near(c.getHappiness().getValue(), 10 + cfg::PlayHappinessWin));
}


// ============================================================================================
//  EXTENSION : monnaie, boutique, sauvegarde, mini-jeux, agressivité
// ============================================================================================

static sf::Event keyUp(sf::Keyboard::Key k) {
    sf::Event e = key(k);
    e.type = sf::Event::KeyReleased;
    return e;
}

static void testWallet() {
    std::cout << "Wallet\n";
    Wallet w(10);
    CHECK(w.getCoins() == 10);
    w.add(5);
    CHECK(w.getCoins() == 15);
    w.add(-3);                                  // un gain négatif est ignoré
    CHECK(w.getCoins() == 15);
    CHECK(w.spend(15));
    CHECK(w.getCoins() == 0);
    CHECK(!w.spend(1));                         // pas assez : refusé, rien débité
    CHECK(w.getCoins() == 0);
    w.setCoins(-4);
    CHECK(w.getCoins() == 0);
    CHECK(w.canAfford(0) && !w.canAfford(1));
}

static void testCatalog() {
    std::cout << "Catalog\n";
    std::set<std::string> ids;
    for (const auto& it : Catalog::all()) {
        CHECK(ids.insert(it.id).second);        // pas d'identifiant en double
        CHECK(it.price >= 0);
        CHECK(!it.name.empty() && !it.description.empty());
    }
    CHECK(Catalog::byCategory(ItemCategory::Accessory).size() == 8);
    CHECK(Catalog::byCategory(ItemCategory::Boost).size() == 5);
    CHECK(Catalog::byCategory(ItemCategory::Theme).size() == 6);
    CHECK(Catalog::find("crown") != nullptr && Catalog::find("crown")->slot == AccessorySlot::Head);
    CHECK(Catalog::find("nope") == nullptr);
    CHECK(Catalog::find(Catalog::defaultTheme())->price == 0);

    // Chaque objet du catalogue a bien ses images dans assets/
    for (const auto& it : Catalog::all()) {
        switch (it.category) {
            case ItemCategory::Accessory:
                for (const char* stage : {"baby", "teen", "adult"})
                    CHECK(Resources::exists("accessories/" + it.id + "_" + stage + ".png"));
                break;
            case ItemCategory::Boost: CHECK(Resources::exists("ui/boost_" + it.id + ".png")); break;
            case ItemCategory::Theme: CHECK(Resources::exists("backgrounds/" + it.id + ".png")); break;
        }
    }
    CHECK(Resources::exists("accessories/pivots.txt"));
    CHECK(Resources::exists("creature/anchors.txt"));
}

static void testInventoryAndShop() {
    std::cout << "Inventory / Shop\n";
    Wallet wallet(400);
    Inventory inv;
    Creature c = make(50.f, 50.f, 50.f);
    ActiveBoosts boosts;

    CHECK(inv.owns("meadow") && inv.getTheme() == "meadow" && inv.getEquipped().empty());

    // Accessoire : acheté et porté tout de suite
    CHECK(Shop::buy("party_hat", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(wallet.getCoins() == 370);
    CHECK(inv.owns("party_hat") && inv.isEquipped("party_hat"));
    CHECK(Shop::buy("party_hat", wallet, inv, c, boosts) == PurchaseResult::AlreadyOwned);
    CHECK(wallet.getCoins() == 370);            // rien débité
    // Un 2e chapeau remplace le 1er (même emplacement)
    CHECK(Shop::buy("cap", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(inv.isEquipped("cap") && !inv.isEquipped("party_hat") && inv.owns("party_hat"));
    // Un accessoire d'un autre emplacement s'ajoute
    CHECK(Shop::buy("bowtie", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(inv.isEquipped("cap") && inv.isEquipped("bowtie"));
    // Enlever / remettre
    CHECK(Shop::toggle("cap", inv) && !inv.isEquipped("cap"));
    CHECK(Shop::toggle("party_hat", inv) && inv.isEquipped("party_hat"));
    CHECK(!Shop::toggle("crown", inv));         // pas possédé
    CHECK(!inv.equip("crown"));

    // Pas assez de pièces
    Wallet poor(10);
    CHECK(Shop::buy("crown", poor, inv, c, boosts) == PurchaseResult::NotEnoughCoins);
    CHECK(poor.getCoins() == 10 && !inv.owns("crown"));
    CHECK(Shop::buy("???", poor, inv, c, boosts) == PurchaseResult::UnknownItem);

    // Thèmes
    CHECK(Shop::buy("night", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(inv.getTheme() == "night");
    CHECK(Shop::toggle("meadow", inv) && inv.getTheme() == "meadow");
    CHECK(!inv.selectTheme("space"));           // pas acheté
    CHECK(inv.getTheme() == "meadow");

    // Boosts instantanés
    const float h0 = c.getHunger().getValue();
    const int coinsBefore = wallet.getCoins();
    CHECK(Shop::buy("feast", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(near(c.getHunger().getValue(), std::min(100.f, h0 + cfg::FeastHungerGain)));   // plafonné à 100
    CHECK(wallet.getCoins() == coinsBefore - Catalog::find("feast")->price);
    CHECK(!inv.owns("feast"));                  // un boost se consomme, il ne se possède pas
    // Jauge déjà pleine : refusé, aucune pièce débitée
    Creature full = make(100.f, 100.f, 100.f);
    const int c2 = wallet.getCoins();
    CHECK(Shop::buy("bath", wallet, inv, full, boosts) == PurchaseResult::NotNeeded);
    CHECK(wallet.getCoins() == c2);
    CHECK(Shop::buy("party", wallet, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(near(c.getHappiness().getValue(), 100.f));   // 50 + 60 plafonné à 100

    // Boosts temporaires
    Wallet rich(500);
    CHECK(Shop::buy("slow", rich, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(near(boosts.getSlowRemaining(), cfg::SlowDecayDuration));
    CHECK(near(boosts.getDecayFactor(), cfg::SlowDecayFactor));
    CHECK(Shop::buy("slow", rich, inv, c, boosts) == PurchaseResult::Ok);      // cumulable
    CHECK(near(boosts.getSlowRemaining(), 2.f * cfg::SlowDecayDuration));
    CHECK(Shop::buy("lucky", rich, inv, c, boosts) == PurchaseResult::Ok);
    CHECK(boosts.getCoinMultiplier() == 2);

    // Restauration (sauvegarde) : on ignore ce qui n'existe pas ou n'est pas à sa place
    Inventory r;
    Equipped worn;
    worn.head = "crown";
    worn.face = "bowtie";                       // un nœud papillon n'est pas un accessoire de visage
    worn.neck = "scarf";                        // pas possédé
    r.restore({"crown", "bowtie", "ghost_item", "feast", "night"}, worn, "night");
    CHECK(r.owns("crown") && r.owns("night") && r.owns("meadow"));
    CHECK(!r.owns("ghost_item") && !r.owns("feast"));
    CHECK(r.isEquipped("crown") && !r.isEquipped("bowtie") && !r.isEquipped("scarf"));
    CHECK(r.getTheme() == "night");
    r.restore({}, Equipped{}, "space");         // thème non possédé : retour à la prairie
    CHECK(r.getTheme() == "meadow");
}

static void testBoostsTime() {
    std::cout << "ActiveBoosts + vitesse de baisse\n";
    ActiveBoosts b;
    CHECK(near(b.getDecayFactor(), 1.f) && b.getCoinMultiplier() == 1);
    b.activate(BoostEffect::SlowDecay);
    b.update(100.f);
    CHECK(near(b.getSlowRemaining(), cfg::SlowDecayDuration - 100.f));
    b.update(1000.f);
    CHECK(near(b.getSlowRemaining(), 0.f) && near(b.getDecayFactor(), 1.f));

    // La potion ralentit les besoins mais pas l'âge
    Creature slow("S"), normal("N");
    slow.update(10.f, 0.5f);
    normal.update(10.f);
    CHECK(near(85.f - slow.getHunger().getValue(), (85.f - normal.getHunger().getValue()) / 2.f));
    CHECK(near(slow.getAge(), 10.f) && near(normal.getAge(), 10.f));
}

static void testSave() {
    std::cout << "Sauvegarde\n";
    SaveData d;
    d.coins = 123;
    d.owned = {"crown", "night", "meadow"};
    d.equipped.head = "crown";
    d.equipped.neck = "";
    d.theme = "night";
    d.hasCreature = true;
    d.name = "Zoé & Co";
    d.hunger = 12.5f;
    d.cleanliness = 77.25f;
    d.happiness = 3.f;
    d.age = 200.5f;
    d.gameTime = 199.75f;
    d.stage = 1;
    d.form = 2;
    d.nextDeadline = 1;
    d.slowLeft = 42.f;
    d.luckyLeft = 7.f;

    SaveData back;
    CHECK(SaveData::fromText(d.toText(), back));
    CHECK(back.coins == 123 && back.owned == d.owned && back.theme == "night");
    CHECK(back.equipped.head == "crown" && back.equipped.face.empty() && back.equipped.neck.empty());
    CHECK(back.hasCreature && back.name == "Zoé & Co");
    CHECK(near(back.hunger, 12.5f) && near(back.cleanliness, 77.25f) && near(back.happiness, 3.f));
    CHECK(near(back.age, 200.5f) && near(back.gameTime, 199.75f));
    CHECK(back.stage == 1 && back.form == 2 && back.nextDeadline == 1);
    CHECK(near(back.slowLeft, 42.f) && near(back.luckyLeft, 7.f));

    // Sans créature : seules les données du profil sont enregistrées
    SaveData profile;
    profile.coins = 50;
    SaveData pb;
    CHECK(SaveData::fromText(profile.toText(), pb) && !pb.hasCreature && pb.coins == 50);

    // Texte invalide ou valeurs absurdes : jamais de plantage, valeurs ramenées dans les limites
    SaveData junk;
    CHECK(!SaveData::fromText("", junk));
    CHECK(!SaveData::fromText("n'importe quoi", junk));
    CHECK(!SaveData::fromText("version=99\ncoins=5\n", junk));
    CHECK(SaveData::fromText("version=1\nhasCreature=1\nname=\nhunger=500\ncleanliness=-20\nhappiness=abc\nstage=9\nform=-3\n"
                             "age=-5\ncoins=-9\nnextDeadline=-2\n", junk));
    CHECK(junk.name == cfg::DefaultName);
    CHECK(near(junk.hunger, 100.f) && near(junk.cleanliness, 0.f) && near(junk.happiness, cfg::InitialNeed));
    CHECK(junk.stage == 2 && junk.form == 0 && near(junk.age, 0.f) && junk.coins == 0 && junk.nextDeadline == 0);

    // Réglages
    Settings s;
    s.fullscreen = true;
    s.vsync = false;
    s.autosave = false;
    const Settings s2 = Settings::fromText(s.toText());
    CHECK(s2.fullscreen && !s2.vsync && !s2.autosave);
    const Settings dflt = Settings::fromText("???");
    CHECK(!dflt.fullscreen && dflt.vsync && dflt.autosave);

    // Fichiers réels dans un dossier temporaire
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() /
                         ("cesichi_test_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    {
        SaveManager sm(dir);
        CHECK(!sm.saveExists());
        CHECK(sm.save(d));
        CHECK(sm.saveExists());
        SaveData loaded;
        CHECK(sm.load(loaded) && loaded.name == "Zoé & Co" && loaded.coins == 123);
        CHECK(sm.save(profile));                 // un profil sans créature : rien à continuer
        CHECK(!sm.saveExists());
        CHECK(sm.save(d));
        CHECK(sm.erase() && !sm.saveExists());
        CHECK(!sm.load(loaded));
        CHECK(sm.saveSettings(s));
        CHECK(sm.loadSettings().fullscreen);
        std::ofstream(dir / "partie.sav") << "fichier abîmé \x01\x02";   // fichier corrompu
        CHECK(!sm.load(loaded) && !sm.saveExists());
    }
    std::error_code ec;
    fs::remove_all(dir, ec);
}

static void testAggression() {
    std::cout << "Agressivité (faim)\n";
    ActionController actions;
    Creature calm = make(60.f, 60.f, 60.f);
    CHECK(actions.poke(calm) == PokeResult::Pet);
    CHECK(near(calm.getHappiness().getValue(), 60.f));          // un câlin ne change rien

    Creature hungry = make(10.f, 60.f, 60.f);
    CHECK(hungry.hasState(CreatureState::Hungry));
    CHECK(actions.poke(hungry) == PokeResult::Bite);
    CHECK(near(hungry.getHappiness().getValue(), 60.f - cfg::BitePenalty));
    CHECK(near(hungry.getHunger().getValue(), 10.f));
    // Le bonheur ne descend jamais sous 0
    Creature sad = make(5.f, 60.f, 1.f);
    CHECK(actions.poke(sad) == PokeResult::Bite);
    CHECK(near(sad.getHappiness().getValue(), 0.f));
    // Une fois nourri, il ne mord plus
    actions.feed(hungry);
    CHECK(!hungry.hasState(CreatureState::Hungry));
    CHECK(actions.poke(hungry) == PokeResult::Pet);
}

static void testRewards() {
    std::cout << "Récompenses\n";
    using K = MiniGameKind;
    using R = MiniGameResult;
    CHECK(ActionController::reward(K::RockPaperScissors, R::Win) == 10);
    CHECK(ActionController::reward(K::RockPaperScissors, R::Draw) == 5);
    CHECK(ActionController::reward(K::RockPaperScissors, R::Lose) == 2);
    CHECK(ActionController::reward(K::Catch, R::Win) == 12);
    CHECK(ActionController::reward(K::Memory, R::Win) == 15);
    CHECK(ActionController::reward(K::Echo, R::Lose) == 3);
    // Gagner rapporte toujours plus que perdre, et un jeu plus dur rapporte au moins autant
    for (int k = 0; k < MiniGameKindCount; ++k) {
        const auto kind = static_cast<K>(k);
        CHECK(ActionController::reward(kind, R::Win) > ActionController::reward(kind, R::Draw));
        CHECK(ActionController::reward(kind, R::Draw) > ActionController::reward(kind, R::Lose));
        CHECK(ActionController::reward(kind, R::Lose) >= 1);
        ActionController a;
        auto game = a.startPlay(kind);
        CHECK(game != nullptr && game->getKind() == kind && !game->isFinished());
    }
    CHECK(ActionController().startPlay()->getKind() == K::RockPaperScissors);
}

static void testCatchGame() {
    std::cout << "CatchGame\n";
    CHECK(CatchGame::pointsFor(CatchGame::ItemKind::Apple) == 1);
    CHECK(CatchGame::pointsFor(CatchGame::ItemKind::Golden) == 3);
    CHECK(CatchGame::pointsFor(CatchGame::ItemKind::Rotten) == -2);
    CHECK(CatchGame::resultForScore(CatchGame::WinScore) == MiniGameResult::Win);
    CHECK(CatchGame::resultForScore(CatchGame::WinScore - 1) == MiniGameResult::Draw);
    CHECK(CatchGame::resultForScore(CatchGame::DrawScore) == MiniGameResult::Draw);
    CHECK(CatchGame::resultForScore(CatchGame::DrawScore - 1) == MiniGameResult::Lose);

    // Un fruit lancé pile sur le panier est rattrapé (vitesse très grande : il arrive avant tout autre tirage)
    auto run = [](CatchGame& g, float seconds) {
        for (float t = 0.f; t < seconds; t += 0.02f) g.update(0.02f);
    };
    CatchGame g(1234);
    CHECK(!g.isPlaying());
    g.update(CatchGame::ReadyTime);
    CHECK(g.isPlaying());
    g.setBasketX(480.f);
    g.spawn(CatchGame::ItemKind::Golden, g.getBasketX(), 2000.f);
    run(g, 0.2f);
    CHECK(g.getScore() == 3);
    g.spawn(CatchGame::ItemKind::Rotten, g.getBasketX(), 2000.f);
    run(g, 0.2f);
    CHECK(g.getScore() == 1);                               // 3 - 2
    g.spawn(CatchGame::ItemKind::Rotten, g.getBasketX(), 2000.f);
    run(g, 0.2f);
    CHECK(g.getScore() == 0);                               // pourrie : -2, mais jamais sous zéro
    // Un fruit qui tombe loin du panier est raté et disparaît
    g.setBasketX(300.f);
    g.spawn(CatchGame::ItemKind::Apple, 700.f, 2000.f);
    run(g, 0.2f);
    CHECK(g.getScore() == 0);
    run(g, 0.2f);
    bool stillThere = false;
    for (const auto& it : g.getItems()) stillThere |= it.speed == 2000.f;
    CHECK(!stillThere);
    // Le panier ne sort pas de la zone
    g.setBasketX(-1000.f);
    CHECK(g.getBasketX() >= CatchGame::FieldLeft + CatchGame::BasketWidth / 2.f - 0.01f);
    g.setBasketX(5000.f);
    CHECK(g.getBasketX() <= CatchGame::FieldRight - CatchGame::BasketWidth / 2.f + 0.01f);
    // Flèches : maintenir la touche déplace le panier, la relâcher l'arrête
    g.setBasketX(480.f);
    g.handleEvent(key(sf::Keyboard::Right));
    g.update(0.1f);
    CHECK(g.getBasketX() > 480.f);
    g.handleEvent(keyUp(sf::Keyboard::Right));
    const float stopped = g.getBasketX();
    g.update(0.1f);
    CHECK(near(g.getBasketX(), stopped));

    // La partie se termine au bout du temps, avec un résultat cohérent avec le score
    CatchGame full(7);
    full.update(CatchGame::ReadyTime);
    for (int i = 0; i < 400 && !full.isFinished(); ++i) full.update(0.1f);
    CHECK(!full.isPlaying() && !full.isFinished());         // écran de résultat affiché, en attente d'un clic
    CHECK(full.getResult() == CatchGame::resultForScore(full.getScore()));
    full.handleEvent(key(sf::Keyboard::Enter));
    CHECK(full.isFinished());
    CHECK(full.getItems().empty());
}

static void testMemoryGame() {
    std::cout << "MemoryGame\n";
    CHECK(MemoryGame::resultForMoves(6) == MiniGameResult::Win);
    CHECK(MemoryGame::resultForMoves(MemoryGame::WinMoves) == MiniGameResult::Win);
    CHECK(MemoryGame::resultForMoves(MemoryGame::WinMoves + 1) == MiniGameResult::Draw);
    CHECK(MemoryGame::resultForMoves(MemoryGame::DrawMoves) == MiniGameResult::Draw);
    CHECK(MemoryGame::resultForMoves(MemoryGame::DrawMoves + 1) == MiniGameResult::Lose);

    for (unsigned seed = 1; seed <= 20; ++seed) {
        MemoryGame g(seed);
        int count[6] = {0, 0, 0, 0, 0, 0};
        for (int i = 0; i < MemoryGame::CardCount; ++i) ++count[g.getSymbol(i)];
        for (int n : count) CHECK(n == 2);                   // 6 symboles, chacun exactement 2 fois
    }

    MemoryGame g(42);
    // Deux cartes différentes : le coup est compté, les cartes se recachent après le délai
    int a = 0, b = -1;
    for (int i = 1; i < MemoryGame::CardCount; ++i)
        if (g.getSymbol(i) != g.getSymbol(a)) { b = i; break; }
    CHECK(g.flip(a));
    CHECK(!g.flip(a));                                       // même carte : refusé
    CHECK(g.flip(b));
    CHECK(g.getMoves() == 1 && g.isLocked() && g.isFaceUp(a) && g.isFaceUp(b));
    int c = -1;
    for (int i = 0; i < MemoryGame::CardCount; ++i)
        if (i != a && i != b) { c = i; break; }
    CHECK(!g.flip(c));                                       // verrouillé pendant l'affichage de l'erreur
    g.update(MemoryGame::MismatchDelay + 0.01f);
    CHECK(!g.isLocked() && !g.isFaceUp(a) && !g.isFaceUp(b));
    CHECK(g.getMoves() == 1);

    // Jeu parfait : 6 coups, victoire
    MemoryGame p(5);
    for (int sym = 0; sym < 6; ++sym) {
        int first = -1, second = -1;
        for (int i = 0; i < MemoryGame::CardCount; ++i) {
            if (p.getSymbol(i) != sym) continue;
            if (first < 0) first = i; else second = i;
        }
        CHECK(p.flip(first));
        CHECK(p.flip(second));
        CHECK(p.isMatched(first) && p.isMatched(second));
        CHECK(!p.flip(first));                               // carte déjà appariée : refusé
    }
    CHECK(p.isAllFound() && p.getMatchedPairs() == 6 && p.getMoves() == 6);
    CHECK(p.getResult() == MiniGameResult::Win);
    CHECK(!p.isFinished());
    p.update(MemoryGame::WinDelay + 0.1f);
    p.handleEvent(key(sf::Keyboard::Enter));
    CHECK(p.isFinished());
}

static void testEchoGame() {
    std::cout << "EchoGame\n";
    CHECK(EchoGame::resultForRounds(EchoGame::WinRounds) == MiniGameResult::Win);
    CHECK(EchoGame::resultForRounds(EchoGame::WinRounds - 1) == MiniGameResult::Draw);
    CHECK(EchoGame::resultForRounds(EchoGame::DrawRounds) == MiniGameResult::Draw);
    CHECK(EchoGame::resultForRounds(EchoGame::DrawRounds - 1) == MiniGameResult::Lose);

    // Partie parfaite : on rejoue exactement la suite à chaque manche
    EchoGame g(99);
    CHECK(g.getSequence().size() == 1 && !g.isWaitingForInput());
    g.press(EchoGame::Up);                                   // avant son tour : ignoré
    CHECK(g.getCompletedRounds() == 0 && !g.hasFailed());
    for (int round = 1; round <= EchoGame::MaxRounds; ++round) {
        g.update(EchoGame::IntroTime + 0.01f);               // (sans effet après la 1re manche)
        for (int guard = 0; guard < 200 && !g.isWaitingForInput(); ++guard) g.update(0.05f);
        CHECK(g.isWaitingForInput());
        CHECK(static_cast<int>(g.getSequence().size()) == round);
        const auto seq = g.getSequence();
        for (int pad : seq) g.press(pad);
        CHECK(g.getCompletedRounds() == round);
        if (round < EchoGame::MaxRounds) g.update(EchoGame::SuccessTime + 0.01f);
    }
    CHECK(g.isShowingResult() && !g.hasFailed());
    CHECK(g.getResult() == MiniGameResult::Win);
    g.handleEvent(key(sf::Keyboard::Enter));
    CHECK(g.isFinished());

    // Erreur à la 3e manche : 2 manches réussies = défaite
    EchoGame f(3);
    for (int round = 1; round <= 3; ++round) {
        for (int guard = 0; guard < 400 && !f.isWaitingForInput(); ++guard) f.update(0.05f);
        const auto seq = f.getSequence();
        if (round < 3) {
            for (int pad : seq) f.press(pad);
            f.update(EchoGame::SuccessTime + 0.01f);
        } else {
            f.press((seq[0] + 1) % 4);                       // mauvais pavé dès le début
        }
    }
    CHECK(f.hasFailed() && f.getCompletedRounds() == 2);
    f.update(EchoGame::FailTime + 0.01f);
    CHECK(f.isShowingResult() && f.getResult() == MiniGameResult::Lose);
    CHECK(!f.isWaitingForInput());
    f.press(EchoGame::Up);                                   // plus de jeu : ignoré
    CHECK(f.getCompletedRounds() == 2);

    // Clavier : les flèches correspondent aux pavés
    EchoGame k(11);
    for (int guard = 0; guard < 200 && !k.isWaitingForInput(); ++guard) k.update(0.05f);
    const int target = k.getSequence()[0];
    const sf::Keyboard::Key keys[4] = {sf::Keyboard::Up, sf::Keyboard::Right, sf::Keyboard::Down, sf::Keyboard::Left};
    k.handleEvent(key(keys[target]));
    CHECK(k.getCompletedRounds() == 1 && !k.hasFailed());
}

static void testEvolutionIndex() {
    std::cout << "EvolutionManager : indice de sauvegarde\n";
    EvolutionManager m;
    CHECK(m.getNextDeadlineIndex() == 0);
    m.setNextDeadlineIndex(1);
    CHECK(m.hasNextDeadline() && near(m.getNextDeadline(), 300.f));
    m.setNextDeadlineIndex(99);                              // ramené à "plus d'échéance"
    CHECK(!m.hasNextDeadline());
    m.setNextDeadlineIndex(-4);
    CHECK(m.getNextDeadlineIndex() == 0);
    // Reprise d'une partie : un Ado sauvegardé ne ré-évolue pas à l'échéance 1
    Creature teen = make(90.f, 90.f, 90.f);
    teen.evolveTo(EvolutionStage::Teen, EvolutionForm::Favorable);
    m.setNextDeadlineIndex(1);
    m.update(teen, 150.f);
    CHECK(teen.getStage() == EvolutionStage::Teen);
    m.update(teen, 300.f);
    CHECK(teen.getStage() == EvolutionStage::Adult);
}

static void testMenuList() {
    std::cout << "MenuList (boutons : clavier et souris)\n";
    auto entry = [](const char* label, bool enabled = true, sf::Keyboard::Key hot = sf::Keyboard::Unknown) {
        MenuEntry e;
        e.label = label;
        e.enabled = enabled;
        e.hotkey = hot;
        return e;
    };
    MenuList list(sf::FloatRect(50.f, 100.f, 300.f, 0.f), 50.f, 10.f);
    list.setEntries({entry("A"), entry("B", false), entry("C", true, sf::Keyboard::X), entry("D")});
    CHECK(list.getSelected() == 0);
    CHECK(list.handleEvent(key(sf::Keyboard::Down)) == -1);
    CHECK(list.getSelected() == 2);                      // « B » est grisé : on le saute
    list.handleEvent(key(sf::Keyboard::Down));
    CHECK(list.getSelected() == 3);
    list.handleEvent(key(sf::Keyboard::Down));
    CHECK(list.getSelected() == 0);                      // retour au début
    list.handleEvent(key(sf::Keyboard::Up));
    CHECK(list.getSelected() == 3);
    CHECK(list.handleEvent(key(sf::Keyboard::Enter)) == 3);
    CHECK(list.handleEvent(key(sf::Keyboard::Space)) == 3);

    CHECK(list.handleEvent(mouseClick(100, 100 + 60 + 10)) == -1);        // clic sur « B » grisé
    CHECK(list.handleEvent(mouseClick(100, 100 + 120 + 10)) == 2);        // clic sur « C »
    CHECK(list.getSelected() == 2);
    CHECK(list.handleEvent(mouseClick(10, 130)) == -1);                   // clic à côté
    list.handleEvent(mouseMove(100, 100 + 180 + 10));                     // survol de « D »
    CHECK(list.getSelected() == 3);
    list.handleEvent(mouseMove(100, 100 + 60 + 10));                      // survol d'un bouton grisé : on ne bouge pas
    CHECK(list.getSelected() == 3);
    CHECK(list.handleEvent(key(sf::Keyboard::X)) == 2);                   // raccourci clavier
    CHECK(list.getSelected() == 2);

    // La première entrée est grisée : le choix passe tout de suite sur la première entrée active.
    MenuList second(sf::FloatRect(0.f, 0.f, 100.f, 0.f), 40.f, 5.f);
    second.setEntries({entry("X", false), entry("Y")});
    CHECK(second.getSelected() == 1);
    second.setEntries({entry("X", false), entry("Y", false)});            // plus rien d'actif : pas de plantage
    CHECK(second.handleEvent(key(sf::Keyboard::Enter)) == -1);
    MenuList empty;
    CHECK(empty.handleEvent(key(sf::Keyboard::Enter)) == -1);

    // Boutons côte à côte : flèches gauche / droite
    MenuList row(sf::FloatRect(100.f, 500.f, 0.f, 0.f), 48.f, 20.f);
    row.setHorizontal(200.f);
    row.setEntries({entry("P"), entry("S"), entry("R")});
    row.handleEvent(key(sf::Keyboard::Right));
    CHECK(row.getSelected() == 1);
    row.handleEvent(key(sf::Keyboard::Down));                             // vertical : sans effet ici
    CHECK(row.getSelected() == 1);
    CHECK(row.handleEvent(mouseClick(100 + 2 * 220 + 10, 520)) == 2);
    row.handleEvent(key(sf::Keyboard::Left));
    CHECK(row.getSelected() == 1);
}

static void testMenuScreens() {
    std::cout << "MenuScreens (menu principal, pause, règles, paramètres...)\n";
    MenuScreens menus;
    MenuContext ctx;

    // --- menu principal ---
    menus.enter(MenuPage::Main);
    CHECK(menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Enter), ctx) == MenuChoice::NewGame);   // « Continuer » grisé
    ctx.sessionActive = true;
    menus.enter(MenuPage::Main);
    CHECK(menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Enter), ctx) == MenuChoice::Continue);
    ctx.sessionActive = false;
    ctx.save.exists = true;                                              // une sauvegarde suffit aussi
    menus.enter(MenuPage::Main);
    CHECK(menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Enter), ctx) == MenuChoice::Continue);
    // ordre : Continuer, Nouvelle partie, Sauvegarde, Règles, Paramètres, Quitter
    const MenuChoice expected[] = {MenuChoice::NewGame, MenuChoice::OpenSave, MenuChoice::OpenRules, MenuChoice::OpenSettings,
                                   MenuChoice::Quit};
    for (MenuChoice want : expected) {
        menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Down), ctx);
        CHECK(menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Enter), ctx) == want);
    }
    CHECK(menus.handleEvent(MenuPage::Main, key(sf::Keyboard::Escape), ctx) == MenuChoice::None);   // rien à quitter
    CHECK(menus.handleEvent(MenuPage::None, key(sf::Keyboard::Enter), ctx) == MenuChoice::None);

    // --- Échap selon la page ---
    CHECK(menus.handleEvent(MenuPage::Pause, key(sf::Keyboard::Escape), ctx) == MenuChoice::Resume);
    for (MenuPage p : {MenuPage::Save, MenuPage::Rules, MenuPage::Settings, MenuPage::GameSelect})
        CHECK(menus.handleEvent(p, key(sf::Keyboard::Escape), ctx) == MenuChoice::Back);
    for (MenuPage p : {MenuPage::ConfirmNew, MenuPage::ConfirmDelete, MenuPage::ConfirmQuit})
        CHECK(menus.handleEvent(p, key(sf::Keyboard::Escape), ctx) == MenuChoice::No);

    // --- questions : « Non » est choisi d'office, Gauche puis Entrée = « Oui » ---
    menus.enter(MenuPage::ConfirmNew);
    CHECK(menus.handleEvent(MenuPage::ConfirmNew, key(sf::Keyboard::Enter), ctx) == MenuChoice::No);
    menus.handleEvent(MenuPage::ConfirmNew, key(sf::Keyboard::Left), ctx);
    CHECK(menus.handleEvent(MenuPage::ConfirmNew, key(sf::Keyboard::Enter), ctx) == MenuChoice::Yes);
    menus.enter(MenuPage::ConfirmDelete);
    CHECK(menus.handleEvent(MenuPage::ConfirmDelete, key(sf::Keyboard::Enter), ctx) == MenuChoice::No);
    menus.enter(MenuPage::ConfirmNew, true);                             // « retour » : le choix reste où il était
    CHECK(menus.handleEvent(MenuPage::ConfirmNew, key(sf::Keyboard::Enter), ctx) == MenuChoice::No);

    // --- règles : 4 pages, flèches gauche / droite ---
    menus.enter(MenuPage::Rules);
    CHECK(menus.getRulesPage() == 0);
    menus.handleEvent(MenuPage::Rules, key(sf::Keyboard::Left), ctx);
    CHECK(menus.getRulesPage() == 0);                                    // pas avant la première page
    for (int i = 1; i <= 3; ++i) {
        menus.handleEvent(MenuPage::Rules, key(sf::Keyboard::Right), ctx);
        CHECK(menus.getRulesPage() == i);
    }
    menus.handleEvent(MenuPage::Rules, key(sf::Keyboard::Right), ctx);
    CHECK(menus.getRulesPage() == 3);                                    // pas après la dernière
    menus.handleEvent(MenuPage::Rules, key(sf::Keyboard::Left), ctx);
    CHECK(menus.getRulesPage() == 2);
    // boutons : Précédent (200 de large) / Suivant / Retour, en bas
    CHECK(menus.handleEvent(MenuPage::Rules, mouseClick(160 + 10, 520), ctx) == MenuChoice::None);
    CHECK(menus.getRulesPage() == 1);
    CHECK(menus.handleEvent(MenuPage::Rules, mouseClick(160 + 220 + 10, 520), ctx) == MenuChoice::None);
    CHECK(menus.getRulesPage() == 2);
    CHECK(menus.handleEvent(MenuPage::Rules, mouseClick(160 + 440 + 10, 520), ctx) == MenuChoice::Back);
    menus.enter(MenuPage::Rules);
    CHECK(menus.getRulesPage() == 0);                                    // on rouvre : première page

    // --- paramètres ---
    menus.enter(MenuPage::Settings);
    CHECK(menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Enter), ctx) == MenuChoice::ToggleFullscreen);
    menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Down), ctx);
    CHECK(menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Enter), ctx) == MenuChoice::ToggleVsync);
    menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Down), ctx);
    CHECK(menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Enter), ctx) == MenuChoice::ToggleAutosave);
    menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Down), ctx);
    CHECK(menus.handleEvent(MenuPage::Settings, key(sf::Keyboard::Enter), ctx) == MenuChoice::Back);

    // --- pause ---
    menus.enter(MenuPage::Pause);
    const MenuChoice pauseOrder[] = {MenuChoice::Resume, MenuChoice::SaveNow, MenuChoice::OpenRules, MenuChoice::OpenSettings,
                                     MenuChoice::ToMenu, MenuChoice::Quit};
    for (int i = 0; i < 6; ++i) {
        CHECK(menus.handleEvent(MenuPage::Pause, key(sf::Keyboard::Enter), ctx) == pauseOrder[i]);
        menus.handleEvent(MenuPage::Pause, key(sf::Keyboard::Down), ctx);
    }

    // --- page Sauvegarde : seules les entrées utiles sont actives ---
    MenuContext none;
    menus.enter(MenuPage::Save);
    CHECK(menus.handleEvent(MenuPage::Save, key(sf::Keyboard::Enter), none) == MenuChoice::Back);   // rien à charger ni à sauvegarder
    MenuContext playing;
    playing.sessionActive = true;
    menus.enter(MenuPage::Save);
    CHECK(menus.handleEvent(MenuPage::Save, key(sf::Keyboard::Enter), playing) == MenuChoice::SaveNow);
    MenuContext saved;
    saved.save.exists = true;
    menus.enter(MenuPage::Save);
    CHECK(menus.handleEvent(MenuPage::Save, key(sf::Keyboard::Enter), saved) == MenuChoice::LoadSave);
    menus.handleEvent(MenuPage::Save, key(sf::Keyboard::Down), saved);   // « Sauvegarder maintenant » est grisé : on le saute
    CHECK(menus.handleEvent(MenuPage::Save, key(sf::Keyboard::Enter), saved) == MenuChoice::DeleteSave);

    // --- choix du mini-jeu : les 4 jeux, leur lettre, puis « Retour » ---
    menus.enter(MenuPage::GameSelect);
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::Enter), ctx) == MenuChoice::PlayGame);
    CHECK(menus.getChosenGame() == MiniGameKind::RockPaperScissors);
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::A), ctx) == MenuChoice::PlayGame);
    CHECK(menus.getChosenGame() == MiniGameKind::Catch);
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::M), ctx) == MenuChoice::PlayGame);
    CHECK(menus.getChosenGame() == MiniGameKind::Memory);
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::E), ctx) == MenuChoice::PlayGame);
    CHECK(menus.getChosenGame() == MiniGameKind::Echo);
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::C), ctx) == MenuChoice::PlayGame);
    CHECK(menus.getChosenGame() == MiniGameKind::RockPaperScissors);
    menus.enter(MenuPage::GameSelect);
    menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::Up), ctx);        // on remonte : « Retour »
    CHECK(menus.handleEvent(MenuPage::GameSelect, key(sf::Keyboard::Enter), ctx) == MenuChoice::Back);
}

static void testShopScreen() {
    std::cout << "ShopScreen (onglets, aperçu, commandes)\n";
    Inventory inv;
    ShopScreen shop;
    shop.open();
    CHECK(shop.getSelected() && shop.getSelected()->id == "party_hat");
    CHECK(shop.handleEvent(key(sf::Keyboard::Down)) == ShopScreen::Command::None);
    CHECK(shop.getSelected()->id == "cap");
    for (int i = 0; i < 10; ++i) shop.handleEvent(key(sf::Keyboard::Down));
    CHECK(shop.getSelected()->id == "scarf");                            // dernier accessoire : on ne dépasse pas
    shop.handleEvent(key(sf::Keyboard::Up));
    CHECK(shop.getSelected()->id == "bowtie");

    // onglets : chacun garde son objet choisi
    shop.handleEvent(key(sf::Keyboard::Right));
    CHECK(shop.getSelected()->category == ItemCategory::Boost && shop.getSelected()->id == "feast");
    shop.handleEvent(key(sf::Keyboard::Right));
    CHECK(shop.getSelected()->category == ItemCategory::Theme && shop.getSelected()->id == "meadow");
    shop.handleEvent(key(sf::Keyboard::Right));                          // retour au premier onglet
    CHECK(shop.getSelected()->id == "bowtie");
    shop.handleEvent(key(sf::Keyboard::Left));
    CHECK(shop.getSelected()->category == ItemCategory::Theme);

    // aperçu : le décor choisi s'affiche avant l'achat, sans rien changer à l'inventaire
    shop.handleEvent(key(sf::Keyboard::Down));
    CHECK(shop.getSelected()->id == "night");
    CHECK(shop.previewTheme(inv) == "night");
    CHECK(inv.getTheme() == "meadow" && !inv.owns("night"));
    CHECK(shop.previewEquipped(inv).empty());                            // sur cet onglet, pas d'accessoire essayé
    shop.handleEvent(key(sf::Keyboard::Right));                          // Accessoires (nœud papillon)
    CHECK(shop.previewTheme(inv) == "meadow");
    CHECK(shop.previewEquipped(inv).neck == "bowtie");
    CHECK(inv.getEquipped().empty());

    // essayer un chapeau remplace celui qui est porté mais garde le reste
    inv.add("cap");
    inv.equip("cap");
    inv.add("scarf");
    inv.equip("scarf");
    shop.open();                                                         // 1er accessoire : chapeau de fête
    const Equipped tried = shop.previewEquipped(inv);
    CHECK(tried.head == "party_hat" && tried.neck == "scarf");
    CHECK(inv.getEquipped().head == "cap");

    // commandes
    CHECK(shop.handleEvent(key(sf::Keyboard::Enter)) == ShopScreen::Command::Activate);
    CHECK(shop.handleEvent(key(sf::Keyboard::Escape)) == ShopScreen::Command::Close);
    CHECK(shop.handleEvent(key(sf::Keyboard::S)) == ShopScreen::Command::Close);

    // souris : onglet « Boosts » (x 200..356, y 70..110), 2e ligne de la liste, bouton principal
    CHECK(shop.handleEvent(mouseClick(260, 90)) == ShopScreen::Command::None);
    CHECK(shop.getSelected()->category == ItemCategory::Boost);
    CHECK(shop.handleEvent(mouseClick(100, 122 + 54 + 20)) == ShopScreen::Command::None);
    CHECK(shop.getSelected()->id == "bath");
    CHECK(shop.handleEvent(mouseClick(700, 560)) == ShopScreen::Command::Activate);
    CHECK(shop.handleEvent(mouseClick(700, 300)) == ShopScreen::Command::None);   // clic dans le vide
    CHECK(shop.getSelected()->id == "bath");
    shop.handleEvent(mouseMove(100, 140));                               // un simple survol ne change pas le choix
    CHECK(shop.getSelected()->id == "bath");

    // à la réouverture, on repart du début
    shop.open();
    CHECK(shop.getSelected()->id == "party_hat");
}

static void testDemoCoins() {
    std::cout << "DemoMode : pièces (touche G)\n";
    DemoMode demo;
    GameClock clk;
    Creature c("D");
    EvolutionManager mgr;
    Wallet wallet(10);

    demo.handleEvent(key(sf::Keyboard::G), clk, c, mgr, wallet);         // démo inactive : ignoré
    CHECK(wallet.getCoins() == 10);
    demo.handleEvent(key(sf::Keyboard::F1), clk, c, mgr, wallet);
    CHECK(demo.isActive());                                              // F1 passe toujours par l'ancienne version
    demo.handleEvent(key(sf::Keyboard::G), clk, c, mgr, wallet);
    CHECK(wallet.getCoins() == 10 + cfg::DemoCoinsStep);
    demo.handleEvent(key(sf::Keyboard::G, true), clk, c, mgr, wallet);
    CHECK(wallet.getCoins() == 10);
    demo.handleEvent(key(sf::Keyboard::G, true), clk, c, mgr, wallet);
    CHECK(wallet.getCoins() == 0);                                       // jamais négatif
    demo.handleEvent(key(sf::Keyboard::T), clk, c, mgr, wallet);         // les autres touches marchent toujours
    CHECK(near(clk.getTimeScale(), 5.f));
}

int main() {
    testNeed();
    testStates();
    testClock();
    testCreatureActions();
    testEvolution();
    testDemo();
    testRockPaperScissors();
    testWallet();
    testCatalog();
    testInventoryAndShop();
    testBoostsTime();
    testSave();
    testAggression();
    testRewards();
    testCatchGame();
    testMemoryGame();
    testEchoGame();
    testEvolutionIndex();
    testMenuList();
    testMenuScreens();
    testShopScreen();
    testDemoCoins();

    std::cout << "\n" << (checks - failures) << " / " << checks << " verifications reussies\n";
    if (failures > 0) {
        std::cout << failures << " ECHEC(S)\n";
        return 1;
    }
    std::cout << "TOUT EST OK\n";
    return 0;
}
