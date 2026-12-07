// Tests des mini-jeux : chifoumi et memory (rejouables grâce à la graine).
#include "check.hpp"
#include "model/MemoryGame.hpp"
#include "model/RockPaperScissors.hpp"

#include <map>

void testMiniGames(TestRunner& t) {
    t.run("chifoumi : qui bat qui", [&] {
        CHECK(RockPaperScissors::judge(Hand::Paper, Hand::Rock) == MiniGameResult::Win);
        CHECK(RockPaperScissors::judge(Hand::Scissors, Hand::Paper) == MiniGameResult::Win);
        CHECK(RockPaperScissors::judge(Hand::Rock, Hand::Scissors) == MiniGameResult::Win);
        CHECK(RockPaperScissors::judge(Hand::Rock, Hand::Paper) == MiniGameResult::Lose);
        CHECK(RockPaperScissors::judge(Hand::Scissors, Hand::Scissors) == MiniGameResult::Draw);
    });

    t.run("chifoumi : 3 manches, 1,5 s d'affichage entre deux", [&] {
        RockPaperScissors game(42);
        CHECK(game.getRound() == 1);
        CHECK(game.play(Hand::Rock));
        CHECK(game.isRevealing());
        CHECK(!game.play(Hand::Rock));   // encore en train de montrer
        CHECK(game.getRound() == 1);
        game.update(1.5f);
        CHECK(game.getRound() == 2);
        CHECK(game.play(Hand::Paper));
        game.update(1.5f);
        CHECK(game.play(Hand::Scissors));
        CHECK(!game.isOver());
        game.update(1.5f);
        CHECK(game.isOver());
        CHECK(!game.play(Hand::Rock));
        CHECK(game.getPlayerScore() + game.getPetScore() <= 3);
    });

    t.run("chifoumi : même graine, mêmes mains", [&] {
        RockPaperScissors a(7), b(7);
        for (int i = 0; i < 3; ++i) {
            a.play(Hand::Rock);
            b.play(Hand::Rock);
            CHECK(a.getPetHand() == b.getPetHand());
            a.update(2.f);
            b.update(2.f);
        }
        CHECK(a.result() == b.result());
    });

    t.run("memory : 12 cartes, 6 paires", [&] {
        MemoryGame game(1);
        std::map<int, int> count;
        for (const MemoryCard& card : game.getCards()) ++count[card.symbol];
        CHECK(game.getCards().size() == 12);
        CHECK(count.size() == 6);
        for (const auto& [symbol, n] : count) CHECK(n == 2);
    });

    t.run("memory : paire ratée visible 0,8 s puis retournée", [&] {
        MemoryGame game(3);
        const auto& cards = game.getCards();
        std::size_t a = 0, b = 1;
        while (cards[b].symbol == cards[a].symbol) ++b;
        CHECK(game.flip(a));
        CHECK(!game.flip(a));
        CHECK(game.flip(b));
        CHECK(game.getMoves() == 1);
        CHECK(!game.flip(5));   // on attend
        game.update(0.5f);
        CHECK(cards[a].faceUp);
        game.update(0.4f);
        CHECK(!cards[a].faceUp);
        CHECK(!cards[b].faceUp);
    });

    t.run("memory parfait : 6 coups = victoire, après un court délai", [&] {
        MemoryGame game(9);
        const auto& cards = game.getCards();
        for (int symbol = 0; symbol < 6; ++symbol)
            for (std::size_t i = 0; i < cards.size(); ++i)
                if (cards[i].symbol == symbol) game.flip(i);
        CHECK(game.getMoves() == 6);
        CHECK(game.allMatched());
        CHECK(!game.isOver());
        game.update(1.f);
        CHECK(game.isOver());
        CHECK(game.result() == MiniGameResult::Win);
    });

    t.run("memory : <= 10 coups victoire, <= 14 égalité, sinon défaite", [&] {
        CHECK(MemoryGame::resultFor(10) == MiniGameResult::Win);
        CHECK(MemoryGame::resultFor(11) == MiniGameResult::Draw);
        CHECK(MemoryGame::resultFor(14) == MiniGameResult::Draw);
        CHECK(MemoryGame::resultFor(15) == MiniGameResult::Lose);
    });
}
