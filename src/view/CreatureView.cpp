#include "view/CreatureView.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <utility>

#include "view/CreatureEffects.hpp"

namespace {
constexpr float CenterX = 480.f;
constexpr float GroundY = 440.f;      // ligne du sol
constexpr float OriginX = 28.f;       // milieu des pieds dans l'image 56 x 56
constexpr float OriginY = 52.f;
constexpr float LungeDistance = 70.f;
constexpr float Pi = 3.14159265f;

// Les dossiers et les animations qu'une espèce peut fournir (assets/creatures/<espèce>/<forme>/<nom>_<n>.png)
const char* const Forms[] = {"baby", "teen_neutral", "teen_favorable", "teen_unfavorable",
                             "adult_neutral", "adult_favorable", "adult_unfavorable"};
const char* const Names[] = {"idle", "happy", "sad", "hungry", "dirty", "sick", "dying", "thriving",
                             "content", "shiny", "eat", "clean", "play", "dead", "bite"};

std::string formKey(EvolutionStage stage, EvolutionForm form) {
    if (stage == EvolutionStage::Baby) return "baby";
    const std::string prefix = stage == EvolutionStage::Teen ? "teen_" : "adult_";
    switch (form) {
        case EvolutionForm::Favorable: return prefix + "favorable";
        case EvolutionForm::Unfavorable: return prefix + "unfavorable";
        case EvolutionForm::Neutral: break;
    }
    return prefix + "neutral";
}

std::string animationFor(CreatureState state) {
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

float headTop(EvolutionStage stage) {   // haut de la tête dans l'image, pour placer les bulles
    if (stage == EvolutionStage::Baby) return 28.f;
    return stage == EvolutionStage::Teen ? 20.f : 12.f;
}
}  // namespace

CreatureView::CreatureView(Assets& assets) : assets(assets) {}

void CreatureView::load(const Species& kind) {
    speciesId = kind.id;
    animations.clear();
    shown = nullptr;
    form.clear();   // l'animation sera choisie de nouveau à la prochaine mise à jour
    for (const char* formName : Forms) {
        for (const char* name : Names) {
            std::vector<const sf::Texture*> frames;
            const std::string prefix = "creatures/" + speciesId + "/" + formName + "/" + name + "_";
            for (int i = 0; assets.exists(prefix + std::to_string(i) + ".png"); ++i)
                frames.push_back(&assets.texture(prefix + std::to_string(i) + ".png"));
            if (!frames.empty()) animations[formName][name] = Animation(std::move(frames));
        }
    }
    if (animations.count("baby") == 0 || animations["baby"].count("idle") == 0)
        std::cerr << "Espèce « " << speciesId << " » : il faut au moins l'image assets/creatures/" << speciesId
                  << "/baby/idle_0.png\n";
}

Animation* CreatureView::pick() {
    // Ce qui manque est remplacé : d'abord « idle » de la même forme, puis la forme « baby »
    const std::array<std::pair<std::string, std::string>, 4> tries = {
        {{form, current}, {form, "idle"}, {"baby", current}, {"baby", "idle"}}};
    for (const auto& [formName, name] : tries) {
        const auto byForm = animations.find(formName);
        if (byForm == animations.end()) continue;
        const auto anim = byForm->second.find(name);
        if (anim != byForm->second.end()) return &anim->second;
    }
    return nullptr;
}

void CreatureView::update(float dt, const Creature& creature, bool dead) {
    if (creature.getSpecies().id != speciesId) load(creature.getSpecies());
    time += dt;
    stage = creature.getStage();
    reactionTimer = std::max(0.f, reactionTimer - dt);
    flashTimer = std::max(0.f, flashTimer - dt);
    growlTimer = std::max(0.f, growlTimer - dt);

    const std::string newForm = formKey(creature.getStage(), creature.getForm());
    const std::string next = chooseAnimation(creature, dead);
    if (newForm != form || next != current) {
        form = newForm;
        current = next;
        shown = pick();
        if (shown) shown->reset();
    }
    if (shown) shown->update(dt);
    bubble = dead ? std::nullopt : creature.dominantState();

    // Affamée : elle bondit en alternant gauche et droite
    aggressive = !dead && creature.isAggressive();
    if (aggressive) {
        lungeClock += dt;
        if (!lunging && lungeClock >= cfg::LungeInterval) {
            startLunge(-lungeDirection);
            lungeClock = 0.f;
        }
    } else if (!lunging) {
        lungeClock = 0.f;
    }
    if (lunging) {
        lungeTimer += dt;
        if (lungeTimer >= cfg::LungeDuration) lunging = false;
    }
    walk(dt);
}

void CreatureView::walk(float dt) {
    // Zone réduite (mode démo, boutique) : elle glisse doucement pour y revenir
    if (offsetX < minOffsetX) offsetX = std::min(minOffsetX, offsetX + 3.f * cfg::WalkSpeed * dt);
    if (offsetX > maxOffsetX) offsetX = std::max(maxOffsetX, offsetX - 3.f * cfg::WalkSpeed * dt);

    // Elle ne se promène que quand elle va bien : 3 s de marche, 2 s de pause
    const bool canWalk = current == "idle" || current == "happy" || current == "content" || current == "shiny" ||
                         current == "thriving";
    if (!canWalk) return;
    phaseTimer += dt;
    if (!moving) {
        if (phaseTimer > 2.f) {
            moving = true;
            phaseTimer = 0.f;
        }
        return;
    }
    offsetX += walkDirection * cfg::WalkSpeed * dt;
    if (offsetX >= maxOffsetX || offsetX <= minOffsetX) {
        offsetX = std::clamp(offsetX, minOffsetX, maxOffsetX);
        walkDirection = -walkDirection;
        moving = false;
        phaseTimer = 0.f;
    }
    if (phaseTimer > 3.f) {
        moving = false;
        phaseTimer = 0.f;
    }
}

std::string CreatureView::chooseAnimation(const Creature& creature, bool dead) const {
    if (dead) return "dead";
    if (lunging) return "bite";
    if (reactionTimer > 0.f) return reaction;
    if (auto state = creature.dominantState()) return animationFor(*state);
    return "idle";
}

void CreatureView::react(const std::string& animation) {
    reaction = animation;
    reactionTimer = cfg::ReactionDuration;
}

void CreatureView::bite(float towardX) {
    startLunge(towardX < feet().x ? -1.f : 1.f);
    lungeClock = 0.f;
}

void CreatureView::flash() {
    flashTimer = cfg::EvolutionFlashDuration;
}

void CreatureView::setWanderRange(float minOffset, float maxOffset, bool snap) {
    minOffsetX = minOffset;
    maxOffsetX = maxOffset;
    if (snap) offsetX = std::clamp(offsetX, minOffsetX, maxOffsetX);
}

void CreatureView::startLunge(float direction) {
    lunging = true;
    lungeTimer = 0.f;
    lungeDirection = direction < 0.f ? -1.f : 1.f;
    growlTimer = cfg::LungeDuration + 0.5f;
}

float CreatureView::lungeOffset() const {
    if (!lunging) return 0.f;
    const float t = std::clamp(lungeTimer / cfg::LungeDuration, 0.f, 1.f);
    return lungeDirection * LungeDistance * std::sin(Pi * t);   // elle avance puis revient
}

sf::Vector2f CreatureView::feet() const {
    return {CenterX + offsetX, GroundY};
}

bool CreatureView::contains(sf::Vector2f p) const {
    const float halfW = stage == EvolutionStage::Baby ? 11.f : stage == EvolutionStage::Teen ? 14.f : 17.f;
    const float height = stage == EvolutionStage::Baby ? 22.f : stage == EvolutionStage::Teen ? 30.f : 38.f;
    const float cx = feet().x + lungeOffset();
    return p.x >= cx - halfW * cfg::PixelScale - 8.f && p.x <= cx + halfW * cfg::PixelScale + 8.f &&
           p.y >= GroundY - height * cfg::PixelScale - 8.f && p.y <= GroundY + 4.f;
}

void CreatureView::draw(sf::RenderTarget& target) const {
    const sf::Vector2f body(feet().x + lungeOffset(), GroundY);
    const float headY = body.y - (OriginY - headTop(stage)) * cfg::PixelScale;

    if (flashTimer > 0.f) effects::evolutionRings(target, body, 1.f - flashTimer / cfg::EvolutionFlashDuration);
    if (aggressive) effects::angerAura(target, body, headY, time);

    if (shown && shown->currentFrame()) {
        sf::Sprite sprite(*shown->currentFrame());
        sprite.setOrigin(OriginX, OriginY);
        sprite.setScale(cfg::PixelScale, cfg::PixelScale);
        sprite.setPosition(body);
        if (flashTimer > 0.f && static_cast<int>(flashTimer * 14.f) % 2 == 0) sprite.setColor(sf::Color(255, 255, 255, 150));
        else if (aggressive) sprite.setColor(sf::Color(255, 150, 140));   // elle rougit de colère
        target.draw(sprite);
    }

    if (aggressive) effects::fangs(target, body);
    if (aggressive && growlTimer > 0.f) effects::growl(target, assets, body, headY, time);
    if (bubble && flashTimer <= 0.f) effects::thoughtBubble(target, assets, body.x, headY, time, *bubble);
}
