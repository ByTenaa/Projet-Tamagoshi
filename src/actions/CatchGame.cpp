#include "actions/CatchGame.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

#include "actions/MiniGameUI.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

constexpr float BasketSpeed = 440.f;   // pixels par seconde avec les flèches

const char* itemFile(CatchGame::ItemKind kind) {
    switch (kind) {
        case CatchGame::ItemKind::Apple: return "ui/catch_apple.png";
        case CatchGame::ItemKind::Golden: return "ui/catch_gold.png";
        default: return "ui/catch_rotten.png";
    }
}

}  // namespace

CatchGame::CatchGame() : rng(std::random_device{}()) {}

CatchGame::CatchGame(unsigned seed) : rng(seed) {}

int CatchGame::pointsFor(ItemKind kind) {
    switch (kind) {
        case ItemKind::Apple: return 1;
        case ItemKind::Golden: return 3;
        default: return -2;
    }
}

MiniGameResult CatchGame::resultForScore(int score) {
    if (score >= WinScore) return MiniGameResult::Win;
    if (score >= DrawScore) return MiniGameResult::Draw;
    return MiniGameResult::Lose;
}

float CatchGame::getTimeLeft() const {
    if (phase == Phase::Ready) return Duration;
    if (phase == Phase::ShowFinal) return 0.f;
    return std::max(0.f, Duration - timer);
}

void CatchGame::setBasketX(float x) {
    const float half = BasketWidth / 2.f;
    basketX = std::clamp(x, FieldLeft + half, FieldRight - half);
}

void CatchGame::spawn(ItemKind kind, float x, float speed) {
    items.push_back({kind, std::clamp(x, FieldLeft + ItemSize / 2.f, FieldRight - ItemSize / 2.f), FieldTop, speed});
}

void CatchGame::spawnRandom() {
    std::uniform_real_distribution<float> pos(FieldLeft + ItemSize, FieldRight - ItemSize);
    std::uniform_real_distribution<float> jitter(0.f, 40.f);
    std::uniform_int_distribution<int> dice(0, 99);
    const int d = dice(rng);
    const ItemKind kind = d < 70 ? ItemKind::Apple : d < 80 ? ItemKind::Golden : ItemKind::Rotten;
    const float speed = 150.f + 90.f * std::min(1.f, timer / Duration) + jitter(rng);   // de plus en plus vite
    spawn(kind, pos(rng), speed);
}

void CatchGame::handleEvent(const sf::Event& event) {
    switch (event.type) {
        case sf::Event::KeyPressed:
            if (event.key.code == sf::Keyboard::Left) leftHeld = true;
            if (event.key.code == sf::Keyboard::Right) rightHeld = true;
            if (phase == Phase::ShowFinal && (event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space))
                finished = true;
            break;
        case sf::Event::KeyReleased:
            if (event.key.code == sf::Keyboard::Left) leftHeld = false;
            if (event.key.code == sf::Keyboard::Right) rightHeld = false;
            break;
        case sf::Event::LostFocus:
            leftHeld = rightHeld = false;
            break;
        case sf::Event::MouseMoved:
            if (phase != Phase::ShowFinal) setBasketX(static_cast<float>(event.mouseMove.x));
            break;
        case sf::Event::MouseButtonPressed:
            if (phase == Phase::ShowFinal && event.mouseButton.button == sf::Mouse::Left) finished = true;
            break;
        default: break;
    }
}

void CatchGame::moveBasket(float dt) {
    if (leftHeld) setBasketX(basketX - BasketSpeed * dt);
    if (rightHeld) setBasketX(basketX + BasketSpeed * dt);
}

void CatchGame::updateItems(float dt) {
    const float top = basketTop();
    for (auto& it : items) it.y += it.speed * dt;
    for (auto& it : items) {
        const bool atBasketHeight = it.y + ItemSize / 2.f >= top && it.y - ItemSize / 2.f <= top + BasketHeight / 2.f;
        const bool inBasket = std::fabs(it.x - basketX) <= BasketWidth / 2.f + ItemSize / 4.f;
        if (atBasketHeight && inBasket) {
            score = std::max(0, score + pointsFor(it.kind));
            it.y = FieldBottom + 1000.f;                 // marqué pour disparition
        }
    }
    items.erase(std::remove_if(items.begin(), items.end(), [](const Item& it) { return it.y - ItemSize / 2.f > FieldBottom; }),
                items.end());
}

void CatchGame::update(float dt) {
    timer += dt;
    switch (phase) {
        case Phase::Ready:
            moveBasket(dt);
            if (timer >= ReadyTime) {
                phase = Phase::Playing;
                timer = 0.f;
                spawnTimer = 0.3f;
            }
            break;
        case Phase::Playing: {
            moveBasket(dt);
            spawnTimer -= dt;
            if (spawnTimer <= 0.f) {
                spawnRandom();
                spawnTimer = std::uniform_real_distribution<float>(0.45f, 0.85f)(rng);
            }
            updateItems(dt);
            if (timer >= Duration) {
                items.clear();
                result = resultForScore(score);
                phase = Phase::ShowFinal;
                timer = 0.f;
            }
            break;
        }
        case Phase::ShowFinal: break;
    }
}

void CatchGame::draw(sf::RenderTarget& window) {
    minigame_ui::frame(window, {160.f, 70.f, 640.f, 460.f}, "ATTRAPE-POMMES");

    // zone de jeu
    sf::RectangleShape field({FieldRight - FieldLeft, FieldBottom - FieldTop});
    field.setPosition(FieldLeft, FieldTop);
    field.setFillColor(sf::Color(190, 226, 250));
    field.setOutlineThickness(4.f);
    field.setOutlineColor(draw::col::Ink);
    window.draw(field);
    sf::RectangleShape grass({FieldRight - FieldLeft, 14.f});
    grass.setPosition(FieldLeft, FieldBottom - 14.f);
    grass.setFillColor(sf::Color(110, 200, 80));
    window.draw(grass);

    draw::text(window, "Score : " + std::to_string(score), Font::Text, 34, draw::col::Ink, 200.f, 112.f);
    char buf[32];
    std::snprintf(buf, sizeof(buf), "Temps : %d s", static_cast<int>(std::ceil(getTimeLeft())));
    draw::text(window, buf, Font::Text, 34, draw::col::Ink, 760.f, 112.f, Align::Right);

    if (phase != Phase::ShowFinal) {
        for (const auto& it : items) {
            draw::icon(window, Resources::texture(itemFile(it.kind)), it.x - ItemSize / 2.f, it.y - ItemSize / 2.f,
                       ItemSize / 16.f);
        }
        draw::icon(window, Resources::texture("ui/catch_basket.png"), basketX - BasketWidth / 2.f, basketTop(), BasketWidth / 32.f);
    }

    if (phase == Phase::Ready) {
        const char* msg = timer < ReadyTime * 0.66f ? "Prêt ?" : "Attrape !";
        draw::text(window, msg, Font::Pixel, 40, draw::col::Ink, 480.f, 280.f, Align::Center);
        minigame_ui::hint(window, "Flèches ou souris.   Échap : abandonner", 488.f);
    } else if (phase == Phase::Playing) {
        minigame_ui::hint(window, "Dorée +3   Rouge +1   Pourrie -2     Échap : abandonner", 488.f);
    } else {
        sf::RectangleShape veil({FieldRight - FieldLeft, FieldBottom - FieldTop});
        veil.setPosition(FieldLeft, FieldTop);
        veil.setFillColor(sf::Color(252, 246, 226, 245));
        window.draw(veil);
        minigame_ui::resultScreen(window, result, "Score final : " + std::to_string(score) + " points",
                                  result == MiniGameResult::Win ? "Quel panier ! Ta patate est ravie."
                                  : result == MiniGameResult::Draw ? "Pas mal du tout, elle s'est bien amusée."
                                                                  : "Raté, mais elle s'est quand même amusée.",
                                  178.f);
    }
}
