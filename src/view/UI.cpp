#include "view/UI.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "model/EvolutionManager.hpp"
#include "view/CreatureEffects.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
constexpr float ButtonW = 170.f;
constexpr float ButtonH = 96.f;
constexpr float ButtonY = 488.f;
constexpr float ButtonGap = 20.f;
constexpr float Width = static_cast<float>(cfg::WindowWidth);
}  // namespace

UI::UI(Assets& assets) : assets(assets), rng(std::random_device{}()) {
    bars.emplace_back("FAIM", "ui/gauge_hunger.png", sf::Vector2f(26.f, 26.f), sf::Color(90, 200, 90));
    bars.emplace_back("PROPRETÉ", "ui/gauge_cleanliness.png", sf::Vector2f(26.f, 64.f), sf::Color(170, 110, 230));
    bars.emplace_back("BONHEUR", "ui/gauge_happiness.png", sf::Vector2f(26.f, 102.f), sf::Color(80, 170, 250));

    // Boutique à gauche, les 3 actions au centre, Menu à droite (ordre de UIButton)
    const float startX = (Width - (3.f * ButtonW + 2.f * ButtonGap)) / 2.f;
    buttons.emplace_back("Boutique", "ui/shop.png", "S", sf::FloatRect(16.f, ButtonY, ButtonW, ButtonH),
                         sf::Color(255, 204, 80));
    buttons.emplace_back("Nourrir (" + std::to_string(cfg::FeedCost) + ")", "ui/action_feed.png", "N",
                         sf::FloatRect(startX, ButtonY, ButtonW, ButtonH), sf::Color(238, 168, 60));
    buttons.emplace_back("Nettoyer", "ui/action_clean.png", "L",
                         sf::FloatRect(startX + ButtonW + ButtonGap, ButtonY, ButtonW, ButtonH), sf::Color(80, 160, 235));
    buttons.emplace_back("Jouer", "ui/action_play.png", "J",
                         sf::FloatRect(startX + 2.f * (ButtonW + ButtonGap), ButtonY, ButtonW, ButtonH),
                         sf::Color(160, 110, 225));
    buttons.emplace_back("Menu", "ui/menu.png", "Échap",
                         sf::FloatRect(Width - 16.f - ButtonW, ButtonY, ButtonW, ButtonH), sf::Color(176, 176, 214));
}

std::optional<UIButton> UI::buttonAt(sf::Vector2f point) const {
    for (std::size_t i = 0; i < buttons.size(); ++i)
        if (buttons[i].contains(point)) return static_cast<UIButton>(i);
    return std::nullopt;
}

void UI::hover(sf::Vector2f point) {
    for (Button& button : buttons) button.setHovered(button.contains(point));
}

void UI::showMessage(const std::string& utf8, float duration) {
    message = utf8;
    messageTimer = duration;
}

void UI::burst(Particle::Kind kind, int count, sf::Vector2f around) {
    std::uniform_real_distribution<float> dx(-70.f, 70.f), dy(-150.f, -60.f), vx(-25.f, 25.f), vy(-70.f, -30.f),
        life(0.9f, 1.5f);
    for (int i = 0; i < count; ++i) {
        const float l = life(rng);
        particles.push_back({kind, {around.x + dx(rng), around.y + dy(rng)}, {vx(rng), vy(rng)}, l, l});
    }
}

void UI::update(float dt) {
    time += dt;
    messageTimer = std::max(0.f, messageTimer - dt);
    for (Particle& p : particles) {
        p.position += p.velocity * dt;
        p.life -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.f; }),
                    particles.end());
}

void UI::draw(sf::RenderTarget& target, const GameSession& session, const CreatureView& view, const DemoMode& demo) {
    const Creature& creature = session.getCreature();
    draw::background(target, assets, session.getShop().getDecor());
    drawCoins(target, session.getCoins());   // sous la créature : sa bulle passe devant
    view.draw(target);
    drawBars(target, creature);
    drawInfo(target, session);
    drawStates(target, creature);
    for (const Button& button : buttons) button.draw(target, assets);
    drawParticles(target);
    if (demo.isActive()) drawDemoPanel(target, session);
    drawMessage(target, demo.isActive());
}

void UI::drawBars(sf::RenderTarget& target, const Creature& creature) {
    draw::panel(target, {16.f, 16.f, 346.f, 134.f}, draw::col::Paper, draw::col::Border);
    const NeedKind kinds[] = {NeedKind::Hunger, NeedKind::Cleanliness, NeedKind::Happiness};
    for (std::size_t i = 0; i < bars.size(); ++i) bars[i].draw(target, assets, creature.getNeed(kinds[i]), time);
}

void UI::drawInfo(sf::RenderTarget& target, const GameSession& session) {
    const Creature& creature = session.getCreature();
    draw::panel(target, {376.f, 16.f, 330.f, 134.f}, draw::col::Paper, draw::col::Border);
    constexpr float cx = 376.f + 165.f;
    draw::text(target, assets, FontId::Title, creature.getName(), 16, draw::col::Ink, cx, 30.f, Align::Center);
    std::string stage = draw::stageName(creature.getStage());
    if (creature.getStage() != EvolutionStage::Baby) stage += " - forme " + draw::formName(creature.getForm());
    draw::text(target, assets, FontId::Text, stage, 28, draw::col::Ink, cx, 54.f, Align::Center);
    draw::text(target, assets, FontId::Text, "Âge " + draw::clock(session.getAge()), 26, draw::col::Muted, cx, 82.f,
               Align::Center);
    const auto next = session.timeToEvolution();
    const std::string evolution = next ? "Évolution dans " + draw::clock(std::ceil(*next)) : "Forme finale";
    draw::text(target, assets, FontId::Text, evolution, 26, draw::col::Muted, cx, 108.f, Align::Center);
}

void UI::drawStates(sf::RenderTarget& target, const Creature& creature) {
    const auto& states = creature.getStates();
    constexpr float LineH = 38.f;
    const float height = 50.f + LineH * static_cast<float>(std::max<std::size_t>(states.size(), 1));
    draw::panel(target, {720.f, 16.f, 224.f, height}, draw::col::Paper, draw::col::Border);
    draw::text(target, assets, FontId::Text, "ÉTATS", 32, draw::col::Ink, 832.f, 18.f, Align::Center);
    if (states.empty()) {
        draw::text(target, assets, FontId::Text, "Rien de spécial", 24, draw::col::Muted, 832.f, 60.f, Align::Center);
        return;
    }
    float y = 56.f;
    for (CreatureState state : states) {
        const bool bad = state == CreatureState::Hungry || state == CreatureState::Dirty ||
                         state == CreatureState::Sad || state == CreatureState::Sick || state == CreatureState::Dying;
        const std::string name = draw::stateName(state, creature.getSpecies());
        draw::icon(target, assets.texture(effects::stateIcon(state)), 732.f, y, 2.f);
        draw::text(target, assets, FontId::Text, name, draw::fitSize(assets, FontId::Text, name, 26, 18, 160.f),
                   bad ? draw::col::Bad : draw::col::Good, 774.f, y + 1.f);
        y += LineH;
    }
}

void UI::drawCoins(sf::RenderTarget& target, int coins) {
    draw::panel(target, {376.f, 158.f, 150.f, 40.f}, draw::col::Paper, draw::col::Border, 3.f);
    draw::icon(target, assets.texture("ui/coin.png"), 386.f, 166.f, 1.5f);
    draw::text(target, assets, FontId::Text, std::to_string(coins), 34, draw::col::Coin, 516.f, 160.f, Align::Right);
}

void UI::drawParticles(sf::RenderTarget& target) {
    for (const Particle& p : particles) {
        const float a = std::clamp(p.life / p.maxLife, 0.f, 1.f);
        const sf::Color tint(255, 255, 255, static_cast<sf::Uint8>(255 * std::min(1.f, a * 1.6f)));
        switch (p.kind) {
            case Particle::Kind::Apple:
                draw::icon(target, assets.texture("ui/action_feed.png"), p.position.x, p.position.y, 2.f, tint);
                break;
            case Particle::Kind::Coin:
                draw::icon(target, assets.texture("ui/coin.png"), p.position.x, p.position.y, 2.f, tint);
                break;
            case Particle::Kind::Heart:
                draw::icon(target, assets.texture("ui/heart.png"), p.position.x, p.position.y, 3.f, tint);
                break;
            case Particle::Kind::Bubble: {
                sf::CircleShape bubble(7.f + 5.f * (1.f - a));
                bubble.setPosition(p.position);
                bubble.setFillColor(sf::Color(200, 235, 255, static_cast<sf::Uint8>(tint.a * 0.55f)));
                bubble.setOutlineThickness(2.f);
                bubble.setOutlineColor(sf::Color(110, 180, 250, tint.a));
                target.draw(bubble);
                break;
            }
        }
    }
}

void UI::drawDemoPanel(sf::RenderTarget& target, const GameSession& session) {
    const sf::Color white(255, 255, 255), hint(190, 185, 230);
    draw::panel(target, {16.f, 156.f, 362.f, 326.f}, sf::Color(20, 18, 44, 228), sf::Color(130, 110, 230), 3.f);
    draw::text(target, assets, FontId::Text, "MODE DÉMO", 34, draw::col::Gold, 30.f, 158.f);

    float y = 196.f;
    auto line = [&](const std::string& s, sf::Color color) {
        draw::text(target, assets, FontId::Text, s, 23, color, 30.f, y);
        y += 21.f;
    };
    const Creature& creature = session.getCreature();
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "Vitesse : x%g   [T]", static_cast<double>(session.getTimeScale()));
    line(buffer, white);
    line("Âge : " + draw::clock(session.getAge()), white);
    line("  Gauche / Droite : -/+ 10 s", hint);
    line("  Bas / Haut : -/+ 60 s", hint);
    const float score = (creature.getNeed(NeedKind::Hunger) + creature.getNeed(NeedKind::Cleanliness) +
                         creature.getNeed(NeedKind::Happiness)) / 3.f;
    line("Moyenne " + std::to_string(static_cast<int>(score)) + " -> forme " +
             draw::formName(EvolutionManager::chooseForm(creature)), white);
    const auto next = session.timeToEvolution();
    line(next ? "Évolution à " + draw::clock(session.getAge() + *next) + "   forcer [E]"
              : std::string("Forme finale"), white);
    line("+10 : F faim, P propreté, B bonheur", white);
    line("  (Maj + lettre : -10)", hint);
    line("Tout à 100 [I]   50 [M]   10 [C]", white);
    line("Recommencer [R]   Pièces +100 [G]", white);
    line("  (Maj + G : -100)", hint);
    line(species::capitalized(species::pronoun(creature.getSpecies())) + " ne meurt pas en démo.", hint);
    line("Quitter : [F1] ou [Tab]", hint);
}

void UI::drawMessage(sf::RenderTarget& target, bool demo) {
    if (messageTimer <= 0.f || message.empty()) return;
    const float alpha = std::min(1.f, messageTimer / 0.5f);
    const float left = demo ? 390.f : 16.f;   // le panneau démo occupe la gauche
    const float right = Width - 16.f;
    const unsigned size = draw::fitSize(assets, FontId::Text, message, 32, 22, right - left - 48.f);
    const float w = draw::textWidth(assets, FontId::Text, message, size) + 48.f;
    const float x = left + (right - left - w) / 2.f;
    draw::panel(target, {x, 444.f, w, 40.f}, sf::Color(34, 28, 70, static_cast<sf::Uint8>(235 * alpha)),
                sf::Color(255, 205, 60, static_cast<sf::Uint8>(255 * alpha)), 3.f, false);
    draw::text(target, assets, FontId::Text, message, size, sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)),
               x + w / 2.f, 447.f + static_cast<float>(32 - size) / 3.f, Align::Center);
}
