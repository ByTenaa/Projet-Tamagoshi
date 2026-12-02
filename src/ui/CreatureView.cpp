#include "ui/CreatureView.hpp"

#include <array>
#include <algorithm>
#include <cmath>
#include <stdexcept>

#include "ui/Accessories.hpp"
#include "ui/DrawUtils.hpp"

namespace {

constexpr float CenterX = 480.f;
constexpr float GroundY = 440.f;                 // ligne de sol dans la fenêtre
constexpr float FrameOriginX = 28.f;             // point d'ancrage dans l'image 56x56 : milieu des pieds
constexpr float FrameOriginY = 52.f;
constexpr float WalkSpeed = 28.f;                // pixels par seconde

const std::array<const char*, 7> SpriteKeys = {"baby",         "teen_neutral",  "teen_favorable", "teen_unfavorable",
                                               "adult_neutral", "adult_favorable", "adult_unfavorable"};
const std::array<const char*, 15> AnimationNames = {"idle",  "happy",    "sad",   "hungry",  "dirty", "sick", "dying",
                                                     "thriving", "content", "shiny", "eat",    "clean", "play", "dead",
                                                     "bite"};
constexpr float LungeDistance = 70.f;            // pixels parcourus pendant un bond

// Hauteur (en pixels logiques depuis le haut de l'image) du sommet de la tête, pour placer la bulle.
float headTop(EvolutionStage s) {
    switch (s) {
        case EvolutionStage::Baby: return 28.f;
        case EvolutionStage::Teen: return 20.f;
        default: return 12.f;
    }
}

bool isNegative(CreatureState s) {
    return s == CreatureState::Sad || s == CreatureState::Hungry || s == CreatureState::Dirty ||
           s == CreatureState::Sick || s == CreatureState::Dying;
}

}  // namespace

CreatureView::CreatureView() {
    for (const char* key : SpriteKeys) {
        for (const char* name : AnimationNames) {
            Animation anim(cfg::FrameTime);
            const std::string prefix = std::string("creature/") + key + "/" + name + "_";
            if (anim.loadFrames(prefix) == 0) throw std::runtime_error("Images introuvables : " + prefix + "*.png");
            sprites[key].emplace(name, std::move(anim));
        }
    }
}

std::string CreatureView::animationFor(CreatureState state) {
    switch (state) {
        case CreatureState::Dying: return "dying";
        case CreatureState::Sick: return "sick";
        case CreatureState::Hungry: return "hungry";
        case CreatureState::Dirty: return "dirty";
        case CreatureState::Sad: return "sad";
        case CreatureState::Thriving: return "thriving";
        case CreatureState::Happy: return "happy";
        case CreatureState::Full: return "content";
        case CreatureState::Clean: return "shiny";
    }
    return "idle";
}

// L'état le plus "important" à montrer quand plusieurs coexistent.
std::optional<CreatureState> CreatureView::dominantState(const Creature& c) const {
    if (c.hasState(CreatureState::Dying)) return CreatureState::Dying;
    if (c.hasState(CreatureState::Sick)) return CreatureState::Sick;

    // Parmi Affamée / Sale / Triste : celui dont la jauge est la plus basse.
    std::optional<CreatureState> worst;
    float worstValue = 1e9f;
    const struct { CreatureState state; float value; } needs[] = {
        {CreatureState::Hungry, c.getHunger().getValue()},
        {CreatureState::Dirty, c.getCleanliness().getValue()},
        {CreatureState::Sad, c.getHappiness().getValue()}};
    for (const auto& n : needs) {
        if (c.hasState(n.state) && n.value < worstValue) {
            worst = n.state;
            worstValue = n.value;
        }
    }
    if (worst) return worst;

    for (CreatureState s : {CreatureState::Thriving, CreatureState::Happy, CreatureState::Full, CreatureState::Clean}) {
        if (c.hasState(s)) return s;
    }
    return std::nullopt;
}

std::string CreatureView::chooseAnimation(const Creature& creature) const {
    if (creature.isDead()) return "dead";
    if (lunging) return "bite";
    if (reactionTimer > 0.f) return reactionName;
    if (auto s = dominantState(creature)) return animationFor(*s);
    return "idle";
}

void CreatureView::setWanderRange(float minOffset, float maxOffset) {
    minOffsetX = minOffset;
    maxOffsetX = maxOffset;
}

void CreatureView::triggerReaction(const std::string& animationName) {
    reactionName = animationName;
    reactionTimer = cfg::ReactionDuration;
}

void CreatureView::triggerEvolutionFlash() { flashTimer = cfg::EvolutionFlashDuration; }

float CreatureView::lungeOffset() const {
    if (!lunging) return 0.f;
    const float t = std::clamp(lungeT / cfg::LungeDuration, 0.f, 1.f);
    return lungeDir * LungeDistance * std::sin(3.14159265f * t);     // il avance, puis revient
}

void CreatureView::startLunge(float direction) {
    lunging = true;
    lungeT = 0.f;
    lungeDir = direction < 0.f ? -1.f : 1.f;
    growlTimer = cfg::LungeDuration + 0.5f;
}

void CreatureView::triggerBite(float towardX) {
    startLunge(towardX < getFeetPosition().x ? -1.f : 1.f);
    lungeClock = 0.f;
}

bool CreatureView::containsPoint(sf::Vector2f p) const {
    // Boîte autour du corps, selon le stade (rayons et cornes des images, x5)
    float halfW = 0.f, height = 0.f;
    switch (stage) {
        case EvolutionStage::Baby: halfW = 11.f; height = 9.f * 2.f + 4.f; break;
        case EvolutionStage::Teen: halfW = 14.f; height = 12.f * 2.f + 6.f; break;
        default: halfW = 17.f; height = 15.f * 2.f + 8.f; break;
    }
    const sf::Vector2f feet = getFeetPosition();
    const float cx = feet.x + lungeOffset();
    return p.x >= cx - halfW * cfg::PixelScale - 8.f && p.x <= cx + halfW * cfg::PixelScale + 8.f &&
           p.y >= feet.y - height * cfg::PixelScale - 8.f && p.y <= feet.y + 4.f;
}

void CreatureView::update(float dt, const Creature& creature) {
    clockTime += dt;
    stage = creature.getStage();
    if (reactionTimer > 0.f) reactionTimer -= dt;
    if (flashTimer > 0.f) flashTimer -= dt;

    // Quelle animation montrer ?
    const std::string key = spriteKey(creature.getStage(), creature.getForm());
    const std::string name = chooseAnimation(creature);
    if (current == nullptr || key != currentKey || name != currentName) {
        current = &sprites.at(key).at(name);
        current->reset();
        currentKey = key;
        currentName = name;
    }
    current->update(dt);
    bubbleState = creature.isDead() ? std::nullopt : dominantState(creature);

    // Affamée : agressive (sauf si elle est trop mal en point pour ça : malade, moribonde ou morte)
    aggressive = !creature.isDead() && creature.hasState(CreatureState::Hungry) && !creature.hasState(CreatureState::Sick) &&
                 !creature.hasState(CreatureState::Dying);
    if (aggressive) {
        lungeClock += dt;
        if (!lunging && lungeClock >= cfg::LungeInterval) {
            startLunge(-lungeDir);                                  // elle alterne gauche / droite
            lungeClock = 0.f;
        }
    } else if (!lunging) {
        lungeClock = 0.f;
    }
    if (lunging) {
        lungeT += dt;
        if (lungeT >= cfg::LungeDuration) lunging = false;
    }
    if (growlTimer > 0.f) growlTimer -= dt;

    // Si la zone de promenade a été réduite, la créature glisse doucement pour y rester.
    if (offsetX < minOffsetX) offsetX = std::min(minOffsetX, offsetX + 3.f * WalkSpeed * dt);
    if (offsetX > maxOffsetX) offsetX = std::max(maxOffsetX, offsetX - 3.f * WalkSpeed * dt);

    // Quand tout va bien (ou à peu près), la créature se promène un peu.
    const bool canWalk = currentName == "idle" || currentName == "happy" || currentName == "content" ||
                         currentName == "shiny" || currentName == "thriving";
    if (canWalk) {
        phaseTimer += dt;
        if (moving) {
            offsetX += direction * WalkSpeed * dt;
            if (offsetX >= maxOffsetX) { offsetX = maxOffsetX; direction = -1.f; moving = false; phaseTimer = 0.f; }
            if (offsetX <= minOffsetX) { offsetX = minOffsetX; direction = 1.f; moving = false; phaseTimer = 0.f; }
            if (phaseTimer > 3.f) { moving = false; phaseTimer = 0.f; }
        } else if (phaseTimer > 2.f) {
            moving = true;
            phaseTimer = 0.f;
        }
    }
}

sf::Vector2f CreatureView::getFeetPosition() const { return {CenterX + offsetX, GroundY}; }

void CreatureView::draw(sf::RenderTarget& window) {
    if (current == nullptr) return;
    const sf::Vector2f feet = getFeetPosition();

    // Anneaux lumineux de l'évolution
    if (flashTimer > 0.f) {
        const float t = 1.f - flashTimer / cfg::EvolutionFlashDuration;   // 0 -> 1
        for (int k = 0; k < 3; ++k) {
            const float tk = std::max(0.f, t - 0.15f * k);
            sf::CircleShape ring(40.f + tk * 260.f);
            ring.setOrigin(ring.getRadius(), ring.getRadius());
            ring.setPosition(feet.x, feet.y - 120.f);
            ring.setFillColor(sf::Color::Transparent);
            ring.setOutlineThickness(8.f * (1.f - tk));
            ring.setOutlineColor(sf::Color(255, 240, 150, static_cast<sf::Uint8>(255 * (1.f - tk))));
            window.draw(ring);
        }
    }

    // Halo rouge qui pulse sous une créature affamée
    if (aggressive) {
        const float pulse = 0.5f + 0.5f * std::sin(clockTime * 7.f);
        sf::CircleShape aura(120.f);
        aura.setOrigin(120.f, 120.f);
        aura.setScale(1.f, 0.30f);
        aura.setPosition(feet.x + lungeOffset(), feet.y - 4.f);
        aura.setFillColor(sf::Color(230, 40, 40, static_cast<sf::Uint8>(50 + 70 * pulse)));
        window.draw(aura);
    }

    const sf::Vector2f body(feet.x + lungeOffset(), feet.y);   // position du corps (décalée pendant un bond)
    sf::Sprite sprite(current->getCurrentFrame());
    sprite.setOrigin(FrameOriginX, FrameOriginY);
    sprite.setScale(cfg::PixelScale, cfg::PixelScale);
    sprite.setPosition(body);
    sf::Color tint = sf::Color::White;
    if (flashTimer > 0.f && static_cast<int>(flashTimer * 14.f) % 2 == 0) tint = sf::Color(255, 255, 255, 150);
    sprite.setColor(tint);
    window.draw(sprite);

    // Accessoires achetés (pas sur le fantôme !)
    if (currentName != "dead") {
        if (const FrameAnchor* a = accessories::anchorFor(currentKey, currentName, current->getFrameIndex())) {
            accessories::draw(window, equipped, stage, *a,
                              {body.x - FrameOriginX * cfg::PixelScale, body.y - FrameOriginY * cfg::PixelScale},
                              cfg::PixelScale, tint);
        }
    }

    // Bulle de grognement : "GRRR !" en étoile rouge qui tremble
    if (growlTimer > 0.f && aggressive) {
        const float shake = std::sin(clockTime * 45.f) * 2.5f;
        const float hx = body.x + 118.f;
        const float hy = body.y - (FrameOriginY - headTop(stage)) * cfg::PixelScale + 6.f + shake;
        sf::ConvexShape burst(20);
        for (std::size_t i = 0; i < 20; ++i) {
            const float ang = 3.14159265f * 2.f * static_cast<float>(i) / 20.f;
            const float r = (i % 2 == 0) ? 54.f : 38.f;
            burst.setPoint(i, {hx + r * std::cos(ang), hy + r * 0.78f * std::sin(ang)});
        }
        burst.setFillColor(sf::Color(224, 48, 48));
        burst.setOutlineThickness(3.f);
        burst.setOutlineColor(sf::Color(255, 248, 225));
        window.draw(burst);
        draw::text(window, "GRRR!", Resources::FontId::Pixel, 12, sf::Color::White, hx, hy - 7.f, draw::Align::Center);
    }

    // Bulle de pensée avec l'icône de l'état principal
    if (bubbleState && flashTimer <= 0.f) {
        const float bob = std::sin(clockTime * 3.f) * 3.f;
        const float cx = body.x;
        const float cy = body.y - (FrameOriginY - headTop(stage)) * cfg::PixelScale - 52.f + bob;
        const bool bad = isNegative(*bubbleState);
        sf::ConvexShape tail(3);
        tail.setPoint(0, {cx - 8.f, cy + 30.f});
        tail.setPoint(1, {cx + 8.f, cy + 30.f});
        tail.setPoint(2, {cx, cy + 42.f});
        tail.setFillColor(draw::col::Cream);
        window.draw(tail);
        draw::panel(window, {cx - 32.f, cy - 32.f, 64.f, 64.f}, draw::col::Cream,
                    bad ? draw::col::Bad : draw::col::Border, 4.f, false);
        draw::icon(window, Resources::texture("ui/state_" + iconName(*bubbleState) + ".png"), cx - 24.f, cy - 24.f, 3.f);
    }
}
