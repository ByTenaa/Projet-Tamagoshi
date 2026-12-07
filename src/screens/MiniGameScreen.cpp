#include "screens/MiniGameScreen.hpp"

#include <cmath>
#include <utility>

#include "Config.hpp"
#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;

float happinessFor(MiniGameResult result) {
    if (result == MiniGameResult::Win) return cfg::PlayHappinessWin;
    return result == MiniGameResult::Draw ? cfg::PlayHappinessDraw : cfg::PlayHappinessLose;
}
}  // namespace

MiniGameScreen::MiniGameScreen(Context& ctx, std::string title) : Screen(ctx), title(std::move(title)) {}

void MiniGameScreen::handleEvent(const sf::Event& event) {
    if (miniGame().isOver()) {   // écran de résultat : Entrée ou clic pour continuer
        if ((event.type == sf::Event::KeyPressed &&
             (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space)) ||
            event.type == sf::Event::MouseButtonPressed)
            finish();
        return;
    }
    if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
        ctx.notify("Partie abandonnée : ni gain, ni perte.");
        ctx.screens.pop();
        return;
    }
    handleGameEvent(event);
}

void MiniGameScreen::update(float realDt) {
    time += realDt;
    miniGame().update(realDt);
}

void MiniGameScreen::finish() {
    const MiniGameResult result = miniGame().result();
    const int coins = ctx.session.finishMiniGame(miniGame());
    const std::string what = result == MiniGameResult::Win ? "Victoire !" : result == MiniGameResult::Draw ? "Égalité." : "Perdu...";
    ctx.notify(what + " Bonheur +" + std::to_string(static_cast<int>(happinessFor(result))) + " et +" +
                std::to_string(coins) + " pièces");
    ctx.save();
    ctx.screens.pop();
}

void MiniGameScreen::draw(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    draw::dim(target, 150);
    draw::panel(target, {160.f, 60.f, 640.f, 480.f}, sf::Color(252, 246, 226, 250), draw::col::Border, 5.f);
    draw::text(target, assets, FontId::Title, title, 24, draw::col::Ink, 480.f, 80.f, Align::Center);
    if (miniGame().isOver()) drawResult(target);
    else drawGame(target);
}

void MiniGameScreen::drawResult(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const MiniGameResult result = miniGame().result();
    const char* headline = "DÉFAITE";
    sf::Color color = draw::col::Bad;
    if (result == MiniGameResult::Win) {
        headline = "VICTOIRE !";
        color = sf::Color(40, 150, 70);
    } else if (result == MiniGameResult::Draw) {
        headline = "ÉGALITÉ";
        color = sf::Color(200, 140, 20);
    }
    const float bob = 4.f * std::sin(time * 4.f);
    draw::text(target, assets, FontId::Text, headline, 72, color, 480.f, 150.f + bob, Align::Center);
    draw::text(target, assets, FontId::Text, statLine(), 34, draw::col::Ink, 480.f, 250.f, Align::Center);

    const int coins = GameSession::coinsFor(result, miniGame().coinFactor());
    const std::string reward = "Bonheur +" + std::to_string(static_cast<int>(happinessFor(result))) + "    Pièces +" +
                               std::to_string(coins);
    draw::text(target, assets, FontId::Text, reward, 34, draw::col::Coin, 480.f, 300.f, Align::Center);
    draw::text(target, assets, FontId::Text,
               "Jouer donne faim (-" + std::to_string(static_cast<int>(cfg::PlayHungerCost)) + ") et salit (-" +
                   std::to_string(static_cast<int>(cfg::PlayCleanlinessCost)) + ").",
               28, draw::col::Muted, 480.f, 350.f, Align::Center);
    if (std::fmod(time, 1.2f) < 0.8f)
        draw::text(target, assets, FontId::Text, "Clique ou appuie sur Entrée pour continuer", 28, draw::col::Ink, 480.f,
                   470.f, Align::Center);
}
