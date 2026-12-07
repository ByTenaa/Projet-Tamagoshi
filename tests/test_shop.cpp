// Tests de la boutique : boosts, décors, pièces.
#include "check.hpp"
#include "model/Shop.hpp"

void testShop(TestRunner& t) {
    t.run("au départ : seule la ferme, gratuite et affichée", [&] {
        Shop shop;
        CHECK(shop.owns("meadow"));
        CHECK(!shop.owns("night"));
        CHECK(shop.getDecor() == "meadow");
        CHECK(shop.getItems().size() == 9);
    });

    t.run("boost : payé puis +60 sur la jauge visée", [&] {
        Shop shop;
        Creature c;
        c.setNeed(NeedKind::Hunger, 30.f);
        int coins = 50;
        CHECK(shop.buy("feast", coins, c) == PurchaseResult::Bought);
        CHECK(coins == 10);
        CHECK_NEAR(c.getNeed(NeedKind::Hunger), 90.f);
    });

    t.run("boost inutile si la jauge est déjà >= 95", [&] {
        Shop shop;
        Creature c;
        c.setNeed(NeedKind::Cleanliness, 95.f);
        int coins = 100;
        CHECK(shop.buy("bath", coins, c) == PurchaseResult::Useless);
        CHECK(coins == 100);
    });

    t.run("pas assez de pièces : rien n'est débité", [&] {
        Shop shop;
        Creature c;
        c.setNeed(NeedKind::Happiness, 10.f);
        int coins = 44;
        CHECK(shop.buy("party", coins, c) == PurchaseResult::NotEnoughCoins);
        CHECK(coins == 44);
        CHECK(shop.buy("space", coins, c) == PurchaseResult::NotEnoughCoins);
        CHECK(!shop.owns("space"));
    });

    t.run("décor : acheté une fois, puis remis gratuitement", [&] {
        Shop shop;
        Creature c;
        int coins = 200;
        CHECK(shop.buy("beach", coins, c) == PurchaseResult::Bought);
        CHECK(coins == 100);
        CHECK(shop.getDecor() == "beach");
        CHECK(shop.buy("meadow", coins, c) == PurchaseResult::DecorApplied);
        CHECK(shop.buy("beach", coins, c) == PurchaseResult::DecorApplied);
        CHECK(coins == 100);
        CHECK(shop.getDecor() == "beach");
    });

    t.run("identifiant inconnu", [&] {
        Shop shop;
        Creature c;
        int coins = 999;
        CHECK(shop.buy("licorne", coins, c) == PurchaseResult::Unknown);
    });

    t.run("restauration : on ignore les décors inconnus", [&] {
        Shop shop;
        shop.restore({"night", "licorne", "feast", "night"}, "licorne");
        CHECK(shop.owns("night"));
        CHECK(shop.owns("meadow"));
        CHECK(!shop.owns("licorne"));
        CHECK(!shop.owns("feast"));
        CHECK(shop.getOwnedDecors().size() == 2);
        CHECK(shop.getDecor() == "meadow");
    });
}
