// Dessine la créature : choisit l'animation selon ses ÉTATS et sa FORME, la fait vivre
// (respiration, saut, tremblement...), la déplace et affiche une bulle d'état.
// (énoncé §3 et §7, diagramme 08)
#pragma once

#include <SFML/Graphics.hpp>
#include <map>
#include <optional>
#include <string>

#include "model/Creature.hpp"
#include "shop/Inventory.hpp"
#include "ui/Animation.hpp"

class CreatureView {
public:
    CreatureView();                                   // charge TOUTES les images de la créature

    void update(float dt, const Creature& creature);  // dt en secondes RÉELLES
    void draw(sf::RenderTarget& window);

    // Réaction visuelle à une action du joueur : "eat", "clean" ou "play".
    void triggerReaction(const std::string& animationName);
    // Flash lumineux quand la créature évolue.
    void triggerEvolutionFlash();

    // Accessoires portés (achetés dans la boutique) : dessinés sur la créature, à chaque image.
    void setAccessories(const Equipped& worn) { equipped = worn; }

    // On l'a dérangée alors qu'elle a faim : elle se jette vers towardX (abscisse du clic) en montrant les crocs.
    void triggerBite(float towardX);
    // Le point (en pixels de la fenêtre) est-il sur la créature ? (pour les clics)
    bool containsPoint(sf::Vector2f point) const;
    // Affamée, donc agressive : elle fume, grogne et fait des bonds menaçants.
    bool isAggressive() const { return aggressive; }

    sf::Vector2f getFeetPosition() const;             // où la créature pose les pieds
    // Zone où elle se promène (en pixels autour du centre). Le panneau du mode démo la réduit
    // pour que la créature ne passe pas derrière lui.
    void setWanderRange(float minOffset, float maxOffset);

private:
    // Choisit l'animation selon les états (priorité : mort > moribonde > malade > pire manque > bien-être).
    std::string chooseAnimation(const Creature& creature) const;
    std::optional<CreatureState> dominantState(const Creature& creature) const;
    static std::string animationFor(CreatureState state);

    using AnimationSet = std::map<std::string, Animation>;     // nom d'animation -> images
    std::map<std::string, AnimationSet> sprites;               // "teen_favorable" -> ses animations

    Animation* current = nullptr;                              // animation en cours (dans 'sprites')
    std::string currentKey;                                    // forme affichée
    std::string currentName;                                   // animation affichée

    EvolutionStage stage = EvolutionStage::Baby;
    std::optional<CreatureState> bubbleState;                  // état affiché dans la bulle

    // Agressivité (faim) : bonds menaçants, "GRRR !", halo rouge
    bool aggressive = false;
    bool lunging = false;
    float lungeT = 0.f;                                        // temps écoulé dans le bond
    float lungeClock = 0.f;                                    // temps depuis le dernier bond
    float lungeDir = 1.f;                                      // vers la droite (+1) ou la gauche (-1)
    float growlTimer = 0.f;                                    // la bulle "GRRR !" reste affichée
    float lungeOffset() const;                                 // décalage horizontal pendant un bond
    void startLunge(float direction);

    Equipped equipped;                                         // accessoires portés

    // Réaction aux actions
    std::string reactionName;
    float reactionTimer = 0.f;
    // Flash d'évolution
    float flashTimer = 0.f;
    // Déplacement "à droite / à gauche" quand tout va bien
    float offsetX = 0.f;
    float minOffsetX = -90.f;
    float maxOffsetX = 90.f;
    float direction = 1.f;
    bool moving = true;
    float phaseTimer = 0.f;
    float clockTime = 0.f;                                     // pour la bulle qui flotte
};
