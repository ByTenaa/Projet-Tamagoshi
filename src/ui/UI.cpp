#include "ui/UI.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "demo/DemoMode.hpp"
#include "time/EvolutionManager.hpp"
#include "time/GameClock.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

std::string formatTime(float seconds) {
    const int total = std::max(0, static_cast<int>(seconds));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", total / 60, total % 60);
    return buf;
}

constexpr float ButtonW = 170.f;
constexpr float ButtonH = 96.f;
constexpr float ButtonY = 488.f;

}  // namespace

UI::UI() : rng(std::random_device{}()) {
    // Boutons d'action (énoncé §5) : même ordre que UIAction::Feed, Clean, Play
    const float startX = (cfg::WindowWidth - (3 * ButtonW + 2 * 20.f)) / 2.f;
    buttons.emplace_back("Nourrir (" + std::to_string(cfg::FeedCost) + ")", "ui/action_feed.png", "N", sf::FloatRect(startX, ButtonY, ButtonW, ButtonH),
                         sf::Color(238, 168, 60));
    buttons.emplace_back("Nettoyer", "ui/action_clean.png", "L", sf::FloatRect(startX + ButtonW + 20.f, ButtonY, ButtonW, ButtonH),
                         sf::Color(80, 160, 235));
    buttons.emplace_back("Jouer", "ui/action_play.png", "J", sf::FloatRect(startX + 2 * (ButtonW + 20.f), ButtonY, ButtonW, ButtonH),
                         sf::Color(160, 110, 225));
    // Boutique à gauche, Menu à droite des trois actions
    buttons.emplace_back("Boutique", "ui/shop.png", "S", sf::FloatRect(16.f, ButtonY, ButtonW, ButtonH), sf::Color(255, 204, 80));
    buttons.emplace_back("Menu", "ui/menu.png", "Esc", sf::FloatRect(cfg::WindowWidth - 16.f - ButtonW, ButtonY, ButtonW, ButtonH),
                         sf::Color(176, 176, 214));

    // Barres de besoins (énoncé §3 et §4)
    bars.emplace_back("FAIM", "ui/gauge_hunger.png", sf::Vector2f(26.f, 26.f), sf::Color(90, 200, 90));
    bars.emplace_back("PROPRETÉ", "ui/gauge_cleanliness.png", sf::Vector2f(26.f, 64.f), sf::Color(170, 110, 230));
    bars.emplace_back("BONHEUR", "ui/gauge_happiness.png", sf::Vector2f(26.f, 102.f), sf::Color(80, 170, 250));
}

// ---------------------------------------------------------------------------------------------
//  Événements et mise à jour
// ---------------------------------------------------------------------------------------------

UIAction UI::handleEvent(const sf::Event& event) {
    static const UIAction byIndex[] = {UIAction::Feed, UIAction::Clean, UIAction::Play, UIAction::OpenShop, UIAction::OpenMenu};

    if (event.type == sf::Event::MouseMoved) {
        const sf::Vector2f p(static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y));
        for (auto& b : buttons) b.setHovered(b.contains(p));
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        const sf::Vector2f p(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            if (buttons[i].isClicked(p)) return byIndex[i];
        }
        // Un clic sur la créature elle-même : on la dérange (câlin, ou morsure si elle a faim).
        if (actionsEnabled && view.containsPoint(p)) {
            lastClick = p;
            return UIAction::Poke;
        }
    } else if (event.type == sf::Event::KeyPressed && actionsEnabled) {
        if (event.key.code == sf::Keyboard::N) return UIAction::Feed;
        if (event.key.code == sf::Keyboard::L) return UIAction::Clean;
        if (event.key.code == sf::Keyboard::J) return UIAction::Play;
        if (event.key.code == sf::Keyboard::S) return UIAction::OpenShop;
        if (event.key.code == sf::Keyboard::Escape) return UIAction::OpenMenu;
    }
    return UIAction::None;
}

void UI::update(float dt, const Creature& creature) {
    time += dt;
    view.update(dt, creature);

    for (auto& p : particles) {
        p.position += p.velocity * dt;
        p.life -= dt;
    }
    particles.erase(std::remove_if(particles.begin(), particles.end(), [](const Particle& p) { return p.life <= 0.f; }),
                    particles.end());
    if (messageTimer > 0.f) messageTimer -= dt;
}

void UI::setActionsEnabled(bool enabled) {
    actionsEnabled = enabled;
    for (auto& b : buttons) b.setEnabled(enabled);
}

void UI::setLayout(SceneLayout newLayout) {
    layout = newLayout;
    switch (layout) {
        case SceneLayout::Normal: view.setWanderRange(-90.f, 90.f); break;
        case SceneLayout::Demo: view.setWanderRange(30.f, 120.f); break;       // à droite du panneau de démo
        case SceneLayout::Menu: view.setWanderRange(40.f, 150.f); break;       // à droite des boutons du menu
        case SceneLayout::Shop: view.setWanderRange(250.f, 250.f); break;      // sous la fiche de l'objet
    }
}

void UI::setHud(const HudData& data) {
    hud = data;
    view.setAccessories(hud.equipped);
}

void UI::onPoke(PokeResult result, sf::Vector2f clickPos) {
    if (result == PokeResult::Bite) {
        view.triggerBite(clickPos.x);
        showMessage("Aïe ! Elle a faim et elle mord !  (Bonheur -" + std::to_string(static_cast<int>(cfg::BitePenalty)) + ")", 2.5f);
    } else {
        view.triggerReaction("play");
        spawnParticles(Particle::Kind::Heart, 3);
    }
}

void UI::onCoins(int amount) {
    spawnParticles(Particle::Kind::Coin, std::clamp(amount / 3 + 1, 1, 8));
}

void UI::setNextEvolution(float secondsLeft) { nextEvolutionIn = secondsLeft; }

void UI::showMessage(const std::string& utf8, float duration) {
    message = utf8;
    messageTimer = duration;
}

void UI::onAction(UIAction action) {
    switch (action) {
        case UIAction::Feed:
            view.triggerReaction("eat");
            spawnParticles(Particle::Kind::Apple, 4);
            break;
        case UIAction::Clean:
            view.triggerReaction("clean");
            spawnParticles(Particle::Kind::Bubble, 10);
            break;
        case UIAction::Play:
            view.triggerReaction("play");
            spawnParticles(Particle::Kind::Heart, 5);
            break;
        case UIAction::None:
        case UIAction::OpenShop:
        case UIAction::OpenMenu:
        case UIAction::Poke: break;    // pas d'animation propre (voir onPoke)
    }
}

void UI::onEvolution(const Creature& creature, int coinsWon) {
    view.triggerEvolutionFlash();
    std::string text = "Évolution ! " + toString(creature.getStage()) + " (forme " + toString(creature.getForm()) + ")";
    if (coinsWon > 0) {
        text += "  +" + std::to_string(coinsWon) + " pièces";
        onCoins(coinsWon);
    }
    showMessage(text, 4.f);
}

void UI::spawnParticles(Particle::Kind kind, int count) {
    std::uniform_real_distribution<float> dx(-70.f, 70.f), dy(-150.f, -60.f), vx(-25.f, 25.f), vy(-70.f, -30.f), life(0.9f, 1.5f);
    const sf::Vector2f feet = view.getFeetPosition();
    for (int i = 0; i < count; ++i) {
        const float l = life(rng);
        particles.push_back({kind, {feet.x + dx(rng), feet.y + dy(rng)}, {vx(rng), vy(rng)}, l, l});
    }
}

// ---------------------------------------------------------------------------------------------
//  Dessin
// ---------------------------------------------------------------------------------------------

void UI::drawBackground(sf::RenderTarget& window) {
    std::string file = "backgrounds/" + hud.theme + ".png";
    if (!Resources::exists(file)) file = "backgrounds/meadow.png";
    sf::Sprite bg(Resources::texture(file));
    bg.setScale(cfg::PixelScale, cfg::PixelScale);
    window.draw(bg);
}

void UI::draw(sf::RenderTarget& window, const Creature& creature) {
    drawBackground(window);
    drawHudExtras(window);          // sous la créature : sa bulle passe devant, jamais derrière
    view.draw(window);
    drawBarsPanel(window, creature);
    drawInfoPanel(window, creature);
    drawStatesPanel(window, creature);
    for (const auto& b : buttons) b.draw(window);
    drawParticles(window);
}

void UI::drawScene(sf::RenderTarget& window) {
    drawBackground(window);
    view.draw(window);
    drawParticles(window);
}

// Compteur de pièces + pastilles des boosts temporaires (sous le panneau du nom).
void UI::drawHudExtras(sf::RenderTarget& window) {
    const sf::Color paper(252, 246, 226, 238);
    draw::panel(window, {376.f, 158.f, 150.f, 40.f}, paper, draw::col::Border, 3.f);
    draw::icon(window, Resources::texture("ui/coin.png"), 384.f, 166.f, 1.5f);
    draw::text(window, std::to_string(hud.coins), Font::Text, 36, sf::Color(176, 112, 0), 516.f, 160.f, Align::Right);

    float x = 536.f;
    const struct { const char* icon; float left; } boosts[] = {{"ui/boost_slow.png", hud.slowLeft}, {"ui/boost_lucky.png", hud.luckyLeft}};
    for (const auto& b : boosts) {
        if (b.left <= 0.f) continue;
        draw::panel(window, {x, 158.f, 112.f, 40.f}, paper, sf::Color(214, 150, 20), 3.f);
        draw::icon(window, Resources::texture(b.icon), x + 6.f, 166.f, 1.5f);
        draw::text(window, formatTime(b.left), Font::Text, 30, draw::col::Ink, x + 104.f, 163.f, Align::Right);
        x += 120.f;
    }
}

void UI::drawBarsPanel(sf::RenderTarget& window, const Creature& creature) {
    draw::panel(window, {16.f, 16.f, 346.f, 134.f}, sf::Color(252, 246, 226, 238), draw::col::Border, 4.f);
    bars[0].draw(window, creature.getHunger());
    bars[1].draw(window, creature.getCleanliness());
    bars[2].draw(window, creature.getHappiness());
}

void UI::drawInfoPanel(sf::RenderTarget& window, const Creature& creature) {
    draw::panel(window, {376.f, 16.f, 330.f, 134.f}, sf::Color(252, 246, 226, 238), draw::col::Border, 4.f);
    const float cx = 376.f + 165.f;
    draw::text(window, creature.getName(), Font::Pixel, 16, draw::col::Ink, cx, 30.f, Align::Center);
    std::string stageLine = toString(creature.getStage());
    if (creature.getStage() != EvolutionStage::Baby) stageLine += " - forme " + toString(creature.getForm());
    draw::text(window, stageLine, Font::Text, 28, draw::col::Ink, cx, 58.f, Align::Center);
    draw::text(window, "Âge " + formatTime(creature.getAge()), Font::Text, 26, sf::Color(110, 100, 150), cx, 88.f, Align::Center);
    std::string evo = "Forme finale";
    if (nextEvolutionIn >= 0.f) evo = "Évolution dans " + formatTime(nextEvolutionIn);
    draw::text(window, evo, Font::Text, 26, sf::Color(110, 100, 150), cx, 112.f, Align::Center);
}

void UI::drawStatesPanel(sf::RenderTarget& window, const Creature& creature) {
    const auto& states = creature.getStates();
    const float lineH = 38.f;
    const float height = 50.f + lineH * static_cast<float>(std::max<std::size_t>(states.size(), 1));
    draw::panel(window, {720.f, 16.f, 224.f, height}, sf::Color(252, 246, 226, 238), draw::col::Border, 4.f);
    draw::text(window, "ÉTATS", Font::Text, 32, draw::col::Ink, 832.f, 20.f, Align::Center);
    if (states.empty()) {
        draw::text(window, "Rien de spécial", Font::Text, 24, sf::Color(130, 120, 160), 832.f, 62.f, Align::Center);
        return;
    }
    float y = 56.f;
    for (CreatureState s : states) {
        const bool bad = s == CreatureState::Sad || s == CreatureState::Hungry || s == CreatureState::Dirty ||
                         s == CreatureState::Sick || s == CreatureState::Dying;
        draw::icon(window, Resources::texture("ui/state_" + iconName(s) + ".png"), 732.f, y, 2.f);
        draw::text(window, toString(s), Font::Text, 26, bad ? sf::Color(190, 50, 50) : sf::Color(40, 130, 70), 774.f, y + 3.f);
        y += lineH;
    }
}

void UI::drawParticles(sf::RenderTarget& window) {
    for (const auto& p : particles) {
        const float a = std::clamp(p.life / p.maxLife, 0.f, 1.f);
        const sf::Uint8 alpha = static_cast<sf::Uint8>(255 * std::min(1.f, a * 1.6f));
        switch (p.kind) {
            case Particle::Kind::Apple:
                draw::icon(window, Resources::texture("ui/action_feed.png"), p.position.x, p.position.y, 2.f, sf::Color(255, 255, 255, alpha));
                break;
            case Particle::Kind::Coin:
                draw::icon(window, Resources::texture("ui/coin.png"), p.position.x, p.position.y, 2.f, sf::Color(255, 255, 255, alpha));
                break;
            case Particle::Kind::Heart:
                draw::icon(window, Resources::texture("ui/heart.png"), p.position.x, p.position.y, 3.f, sf::Color(255, 255, 255, alpha));
                break;
            case Particle::Kind::Bubble: {
                sf::CircleShape c(7.f + 5.f * (1.f - a));
                c.setPosition(p.position);
                c.setFillColor(sf::Color(200, 235, 255, static_cast<sf::Uint8>(alpha * 0.55f)));
                c.setOutlineThickness(2.f);
                c.setOutlineColor(sf::Color(110, 180, 250, alpha));
                window.draw(c);
                break;
            }
        }
    }
}

void UI::drawMessage(sf::RenderTarget& window) {
    if (messageTimer <= 0.f || message.empty()) return;
    const float alpha = std::min(1.f, messageTimer / 0.5f);
    // Le panneau du mode démo occupe la gauche de l'écran : le bandeau se glisse alors à sa droite, en plus petit si besoin.
    const float left = layout == SceneLayout::Demo ? 390.f : 16.f;
    const float right = static_cast<float>(cfg::WindowWidth) - 16.f;
    unsigned size = 34;
    float w = draw::textWidth(message, Font::Text, size) + 48.f;
    for (unsigned smaller : {30u, 26u, 24u}) {
        if (w <= right - left) break;
        size = smaller;
        w = draw::textWidth(message, Font::Text, size) + 48.f;
    }
    const float x = left + (right - left - w) / 2.f;
    // Au-dessus des boutons, sous les pieds du monstre : ne cache ni les jauges, ni les pièces, ni la créature.
    draw::panel(window, {x, 436.f, w, 46.f}, sf::Color(34, 28, 70, static_cast<sf::Uint8>(235 * alpha)),
                sf::Color(255, 205, 60, static_cast<sf::Uint8>(255 * alpha)), 3.f, false);
    draw::text(window, message, Font::Text, size, sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)),
               x + w / 2.f, 441.f + static_cast<float>(34 - size) / 3.f, Align::Center);
}

// ---------------------------------------------------------------------------------------------
//  Écrans annexes
// ---------------------------------------------------------------------------------------------

void UI::drawNameScreen(sf::RenderTarget& window, const Creature& creature, const std::string& nameUtf8) {
    drawBackground(window);
    view.draw(window);
    draw::panel(window, {170.f, 24.f, 620.f, 262.f}, sf::Color(252, 246, 226, 245), draw::col::Border, 5.f);
    draw::text(window, "CESICHI", Font::Pixel, 40, draw::col::Ink, 480.f, 44.f, Align::Center);
    draw::text(window, "Ta nouvelle patate vient de germer !", Font::Text, 30, sf::Color(110, 100, 150), 480.f, 100.f, Align::Center);
    draw::text(window, "Comment va-t-elle s'appeler ?", Font::Text, 34, draw::col::Ink, 480.f, 134.f, Align::Center);

    draw::panel(window, {260.f, 178.f, 440.f, 52.f}, sf::Color(255, 255, 255), draw::col::Ink, 4.f, false);
    const bool cursor = std::fmod(time, 1.f) < 0.6f;
    const std::string shown = nameUtf8 + (cursor ? "_" : " ");
    draw::text(window, shown, Font::Pixel, 20, draw::col::Ink, 280.f, 194.f);
    draw::text(window, "Entrée pour valider (vide = " + std::string(cfg::DefaultName) + ")", Font::Text, 26,
               sf::Color(110, 100, 150), 480.f, 242.f, Align::Center);
    (void)creature;
}

void UI::drawGameOverScreen(sf::RenderTarget& window, const Creature& creature) {
    sf::RectangleShape dim({static_cast<float>(cfg::WindowWidth), static_cast<float>(cfg::WindowHeight)});
    dim.setFillColor(sf::Color(10, 5, 30, 150));
    window.draw(dim);
    draw::panel(window, {170.f, 50.f, 620.f, 270.f}, sf::Color(252, 246, 226, 245), sf::Color(190, 60, 60), 5.f);
    draw::text(window, "GAME OVER", Font::Pixel, 32, sf::Color(190, 50, 50), 480.f, 72.f, Align::Center);
    draw::text(window, creature.getName() + " n'a pas survécu...", Font::Text, 36, draw::col::Ink, 480.f, 134.f, Align::Center);
    draw::text(window, "Stade atteint : " + toString(creature.getStage()) + "   Âge : " + formatTime(creature.getAge()),
               Font::Text, 30, sf::Color(110, 100, 150), 480.f, 182.f, Align::Center);
    draw::text(window, "Ses 3 jauges sont tombées à zéro.", Font::Text, 28, sf::Color(110, 100, 150), 480.f, 216.f, Align::Center);
    draw::text(window, "Entrée : nouvelle patate     Échap : menu", Font::Text, 30, draw::col::Ink, 480.f, 262.f, Align::Center);
}

void UI::drawDemoPanel(sf::RenderTarget& window, const DemoMode& demo, const GameClock& clock,
                       const EvolutionManager& evolution, const Creature& creature) {
    (void)demo;
    const sf::Color white(255, 255, 255), hint(190, 185, 230), gold = draw::col::Gold;
    draw::panel(window, {16.f, 156.f, 362.f, 326.f}, sf::Color(20, 18, 44, 228), sf::Color(130, 110, 230), 3.f);
    draw::text(window, "MODE DÉMO", Font::Text, 34, gold, 30.f, 160.f);

    char buf[96];
    float y = 200.f;
    auto line = [&](const std::string& s, sf::Color c) {
        draw::text(window, s, Font::Text, 23, c, 30.f, y);
        y += 22.f;
    };
    std::snprintf(buf, sizeof(buf), "Vitesse : x%g   [T]", clock.getTimeScale());
    line(buf, white);
    line("Temps de jeu : " + formatTime(clock.getGameTime()), white);
    line("  Gauche/Droite : -/+ 10 s", hint);
    line("  Haut/Bas : +/- 60 s", hint);
    std::snprintf(buf, sizeof(buf), "Score : %d -> forme ", static_cast<int>(EvolutionManager::computeScore(creature)));
    line(buf + toString(evolution.determineForm(creature)), white);
    line(evolution.hasNextDeadline() ? "Prochaine échéance : " + formatTime(evolution.getNextDeadline())
                                     : std::string("Plus d'échéance (forme finale)"),
         white);
    line("Jauges : F faim, P propreté, B bonheur", white);
    line("  (Maj + lettre : diminuer de 10)", hint);
    line("Tout à 100 [I]   50 [M]   10 [C]", white);
    line("Évolution [E]    Réinitialiser [R]", white);
    line("Pièces +100 : [G]   (Maj : -100)", white);
    line("Quitter la démo : [F1] ou [Tab]", hint);
}
