// GameSession : la partie en cours (créature, temps, évolution, pièces, boutique) ; la porte d'entrée des écrans vers le modèle.
#pragma once

#include <optional>
#include <string>
#include <vector>

#include "model/ActionController.hpp"
#include "model/Creature.hpp"
#include "model/EvolutionManager.hpp"
#include "model/GameClock.hpp"
#include "model/GameEvent.hpp"
#include "model/MiniGame.hpp"
#include "model/SaveData.hpp"
#include "model/Shop.hpp"

class GameSession {
public:
    GameSession();

    // Début de partie (kind : l'espèce choisie ; sans précision, la première du catalogue)
    void newGame(const std::string& name, const Species& kind = species::at(0));       // tout repart de zéro
    void adoptNewPet(const std::string& name, const Species& kind = species::at(0));   // pièces et décors gardés
    bool hasPet() const { return alive; }   // une créature vivante à continuer

    // Actions du joueur
    bool feed();                                 // false : pas assez de pièces, rien n'est débité
    void clean();
    PokeResult poke();
    int finishMiniGame(const MiniGame& game);    // bonheur, faim, propreté, pièces ; renvoie les pièces gagnées
    PurchaseResult buy(const std::string& itemId);

    // Le temps passe (dt réel) ; ce qui s'est passé tout seul est récupéré avec takeEvents()
    void update(float realDt);
    std::vector<GameEvent> takeEvents();

    // Lecture
    const Creature& getCreature() const { return creature; }
    int getCoins() const { return coins; }
    const Shop& getShop() const { return shop; }
    float getAge() const { return clock.getGameTime(); }
    float getTimeScale() const { return clock.getScale(); }
    std::optional<float> timeToEvolution() const;   // vide : forme finale
    static int coinsFor(MiniGameResult result, float factor);   // pièces gagnées à un mini-jeu

    // Sauvegarde
    SaveData toSaveData() const;
    void loadSaveData(const SaveData& data);

private:
    friend class DemoMode;   // les outils de test touchent directement au temps, aux jauges, aux pièces

    void rewardEvolution();          // pièces offertes + évènement Evolved
    void checkAggressionAndDeath();

    Creature creature;
    GameClock clock;
    EvolutionManager evolution;
    ActionController actions;
    Shop shop;
    int coins = cfg::StartingCoins;
    std::vector<GameEvent> events;
    bool alive = false;
    bool wasAggressive = false;
    bool immortal = false;   // mode démo : la créature ne meurt pas
};
