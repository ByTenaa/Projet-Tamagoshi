#include "screens/RpsScreen.hpp"

#include <cmath>
#include <random>

#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
const char* const Icons[] = {"ui/rps_rock.png", "ui/rps_paper.png", "ui/rps_scissors.png"};
const char* const Labels[] = {"Pierre [P]", "Feuille [F]", "Ciseaux [C]"};
constexpr float ShakeTime = 0.5f;   // « chi-fou-mi » : les poings tremblent avant de montrer les mains
}  // namespace

RpsScreen::RpsScreen(Context& ctx) : MiniGameScreen(ctx, "CHIFOUMI"), rps(std::random_device{}()) {}

sf::FloatRect RpsScreen::choiceRect(int index) {
    return {260.f + 150.f * static_cast<float>(index), 230.f, 140.f, 190.f};
}

void RpsScreen::handleGameEvent(const sf::Event& event) {
    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::P) rps.play(Hand::Rock);
        if (event.key.code == sf::Keyboard::F) rps.play(Hand::Paper);
        if (event.key.code == sf::Keyboard::C) rps.play(Hand::Scissors);
        return;
    }
    if (event.type != sf::Event::MouseMoved && event.type != sf::Event::MouseButtonPressed) return;
    const sf::Vector2f p = event.type == sf::Event::MouseMoved
                               ? sf::Vector2f(float(event.mouseMove.x), float(event.mouseMove.y))
                               : sf::Vector2f(float(event.mouseButton.x), float(event.mouseButton.y));
    hovered = -1;
    for (int i = 0; i < 3; ++i)
        if (choiceRect(i).contains(p)) hovered = i;
    if (event.type == sf::Event::MouseButtonPressed && hovered >= 0) rps.play(static_cast<Hand>(hovered));
}

std::string RpsScreen::petName() const {   // « Patate » : le nom de l'espèce de la créature
    return species::capitalized(ctx.session.getCreature().getSpecies().name);
}

std::string RpsScreen::statLine() const {
    return "Score : toi " + std::to_string(rps.getPlayerScore()) + " - " + std::to_string(rps.getPetScore()) +
           " " + std::string(ctx.session.getCreature().getSpecies().name);
}

void RpsScreen::drawGame(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    draw::text(target, assets, FontId::Text,
               "Manche " + std::to_string(rps.getRound()) + " / " + std::to_string(cfg::RpsRounds) + "      Toi " +
                   std::to_string(rps.getPlayerScore()) + " - " + std::to_string(rps.getPetScore()) + " " + petName(),
               32, draw::col::Ink, 480.f, 120.f, Align::Center);
    draw::text(target, assets, FontId::Text, "P : pierre    F : feuille    C : ciseaux    Échap : abandonner", 24,
               draw::col::Muted, 480.f, 494.f, Align::Center);
    if (rps.isRevealing()) return drawReveal(target);

    draw::text(target, assets, FontId::Text, "Choisis ta main !", 34, draw::col::Muted, 480.f, 172.f, Align::Center);
    for (int i = 0; i < 3; ++i) {
        sf::FloatRect r = choiceRect(i);
        const bool hover = i == hovered;
        if (hover) r.top -= 4.f;
        draw::panel(target, r, hover ? draw::col::Selected : sf::Color::White,
                    hover ? draw::col::SelectedBorder : draw::col::Border, 4.f);
        draw::icon(target, assets.texture(Icons[i]), r.left + 22.f, r.top + 26.f, 4.f);
        draw::text(target, assets, FontId::Text, Labels[i], 26, draw::col::Ink, r.left + r.width / 2.f, r.top + 140.f,
                   Align::Center);
    }
}

void RpsScreen::drawReveal(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const float elapsed = rps.getRevealElapsed();
    const bool shaking = elapsed < ShakeTime;
    const float shake = shaking ? std::abs(std::sin(elapsed * 25.f)) * -18.f : 0.f;
    const struct {
        std::string who;
        Hand hand;
        float x;
    } sides[] = {{"Toi", *rps.getPlayerHand(), 330.f}, {petName(), *rps.getPetHand(), 630.f}};
    for (const auto& side : sides) {
        draw::text(target, assets, FontId::Text, side.who, 32, draw::col::Ink, side.x, 170.f, Align::Center);
        const int hand = shaking ? 0 : static_cast<int>(side.hand);   // en tremblant : le poing (pierre)
        draw::icon(target, assets.texture(Icons[hand]), side.x - 72.f, 220.f + shake, 6.f);
    }
    draw::text(target, assets, FontId::Title, "VS", 20, draw::col::Muted, 480.f, 280.f, Align::Center);
    if (shaking) return;

    const MiniGameResult round = rps.getLastRound();
    const char* text = round == MiniGameResult::Win ? "Gagné !" : round == MiniGameResult::Lose ? "Perdu..." : "Égalité";
    const sf::Color color = round == MiniGameResult::Win    ? sf::Color(40, 150, 70)
                            : round == MiniGameResult::Lose ? draw::col::Bad
                                                            : sf::Color(200, 140, 20);
    draw::text(target, assets, FontId::Text, text, 48, color, 480.f, 390.f, Align::Center);
}
