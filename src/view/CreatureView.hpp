// CreatureView : dessine la créature (animation selon son état, promenade, bonds) avec les images de son espèce.
#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <optional>
#include <string>

#include "model/Creature.hpp"
#include "view/Animation.hpp"
#include "view/Assets.hpp"

// Les images sont lues dans assets/creatures/<espèce>/<forme>/<animation>_<n>.png (voir docs/AJOUTER.md).
// Une animation absente est remplacée par « idle », une forme absente par « baby » : il suffit de
// baby/idle_0.png pour qu'une nouvelle espèce s'affiche.
class CreatureView {
public:
    explicit CreatureView(Assets& assets);

    void update(float dt, const Creature& creature, bool dead);
    void react(const std::string& animation);   // « eat », « clean », « play » pendant 1,3 s
    void bite(float towardX);                   // bond vers le clic
    void flash();                               // éclat d'évolution
    // Où elle peut se promener (autour du centre) ; snap : elle y est placée tout de suite
    void setWanderRange(float minOffset, float maxOffset, bool snap = false);

    void draw(sf::RenderTarget& target) const;
    bool contains(sf::Vector2f point) const;
    sf::Vector2f feet() const;

private:
    void load(const Species& kind);   // lit toutes les images de l'espèce
    Animation* pick();                // l'animation à montrer, avec les remplacements si des images manquent
    std::string chooseAnimation(const Creature& creature, bool dead) const;
    float lungeOffset() const;
    void startLunge(float direction);
    void walk(float dt);

    Assets& assets;
    std::string speciesId;   // espèce dont les images sont chargées
    std::map<std::string, std::map<std::string, Animation>> animations;   // forme -> nom -> animation
    Animation* shown = nullptr;
    std::string form;
    std::string current = "idle";
    EvolutionStage stage = EvolutionStage::Baby;
    std::optional<CreatureState> bubble;
    bool aggressive = false;
    float time = 0.f;

    std::string reaction;
    float reactionTimer = 0.f;
    float flashTimer = 0.f;

    float offsetX = 0.f, minOffsetX = -90.f, maxOffsetX = 90.f;
    float walkDirection = 1.f, phaseTimer = 0.f;
    bool moving = false;

    bool lunging = false;
    float lungeTimer = 0.f, lungeClock = 0.f, lungeDirection = 1.f, growlTimer = 0.f;
};
