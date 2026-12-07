// Config.hpp : toutes les valeurs d'équilibrage et de rythme du jeu, au même endroit.
#pragma once

#include <array>
#include <cstddef>

// Pour régler le jeu (vitesse des besoins, dates d'évolution, prix...), on ne touche qu'à ce fichier.
// Les positions à l'écran, elles, sont en tête de chaque fichier de view/ et screens/.
namespace cfg {

// --- Fenêtre ---------------------------------------------------------------------------------
constexpr unsigned WindowWidth = 960;
constexpr unsigned WindowHeight = 600;
constexpr const char* WindowTitle = "Cesichi";
constexpr float PixelScale = 5.f;              // un pixel des dessins = 5 pixels à l'écran
constexpr float MaxFrameDt = 0.1f;             // un dt réel plus grand (fenêtre déplacée...) est coupé

// --- Besoins ---------------------------------------------------------------------------------
constexpr float NeedMin = 0.f;
constexpr float NeedMax = 100.f;
constexpr float InitialNeed = 85.f;            // valeur de départ des 3 jauges
constexpr float AlmostFullThreshold = 80.f;    // presque plein : valeur >= 80
constexpr float AlmostEmptyThreshold = 20.f;   // presque vide  : valeur <= 20

// --- Espèces de créatures --------------------------------------------------------------------
// Une ligne de AllSpecies = une créature que le joueur peut adopter (la première est celle par défaut).
// Ses images vont dans assets/creatures/<id>/ : voir docs/AJOUTER.md, « Ajouter une créature ».
// Avec plusieurs espèces, l'écran du nom propose de choisir (flèches gauche / droite).
struct Species {
    const char* id;            // nom du dossier d'images : minuscules, sans espace ni accent
    const char* name;          // nom commun, en minuscules : « patate »
    bool feminine;             // accords des phrases : « elle est née » ou « il est né »
    float hungerDecay;         // pertes par seconde DE JEU (donc accélérées par le mode démo)
    float cleanlinessDecay;
    float happinessDecay;
    const char* description;   // une ligne montrée quand on choisit l'espèce
};
inline constexpr Species AllSpecies[] = {
    {"potato", "patate", true, 0.55f, 0.35f, 0.45f, "Gourmande et câline, elle grandit vite."},
};

// --- Actions du joueur -----------------------------------------------------------------------
constexpr int FeedCost = 5;                    // un repas coûte 5 pièces
constexpr float FeedHungerGain = 30.f;
constexpr float FeedHappinessGain = 4.f;
constexpr float CleanCleanlinessGain = 35.f;
constexpr float PlayHappinessWin = 35.f;       // bonheur après un mini-jeu gagné...
constexpr float PlayHappinessDraw = 22.f;      // ... nul ...
constexpr float PlayHappinessLose = 12.f;      // ... perdu (on s'est quand même amusé)
constexpr float PlayHungerCost = 6.f;          // jouer donne faim...
constexpr float PlayCleanlinessCost = 8.f;     // ... et salit
constexpr float BitePenalty = 4.f;             // une patate agressive qu'on dérange mord : bonheur -4
constexpr float PokeCooldown = 1.2f;           // secondes réelles entre deux clics sur la patate

// --- Évolution -------------------------------------------------------------------------------
// Échéances en secondes de jeu : Bébé -> Ado à 2 min, Ado -> Adulte à 5 min
inline constexpr std::array<float, 2> EvolutionDeadlines = {120.f, 300.f};
constexpr float FavorableScore = 65.f;         // moyenne des besoins >= 65 -> forme favorable
constexpr float UnfavorableScore = 35.f;       // moyenne < 35 -> forme défavorable, sinon neutre
constexpr int EvolutionCoinsFavorable = 40;
constexpr int EvolutionCoinsNeutral = 25;
constexpr int EvolutionCoinsUnfavorable = 10;

// --- Pièces et mini-jeux ---------------------------------------------------------------------
constexpr int StartingCoins = 30;
constexpr int CoinsWin = 10;                   // gain de base, multiplié par le facteur du mini-jeu
constexpr int CoinsDraw = 5;
constexpr int CoinsLose = 2;
constexpr float RpsCoinFactor = 1.f;
constexpr float MemoryCoinFactor = 1.5f;
constexpr int RpsRounds = 3;
constexpr float RpsRevealDuration = 1.5f;      // les deux mains restent visibles 1,5 s
constexpr int MemoryColumns = 4;
constexpr int MemoryRows = 3;                  // 12 cartes = 6 paires
constexpr float MemoryMismatchDelay = 0.8f;    // deux cartes différentes restent visibles 0,8 s
constexpr float MemoryEndDelay = 0.9f;         // la dernière paire reste visible avant le résultat
constexpr int MemoryWinMoves = 10;             // <= 10 coups : victoire
constexpr int MemoryDrawMoves = 14;            // <= 14 coups : égalité, sinon défaite

// --- Boutique --------------------------------------------------------------------------------
constexpr int FeastPrice = 40;                 // Festin royal : faim +60
constexpr int BathPrice = 35;                  // Bain moussant : propreté +60
constexpr int PartyPrice = 45;                 // Grande fête : bonheur +60
constexpr float BoostGain = 60.f;
constexpr float BoostUselessAbove = 95.f;      // boost refusé si la jauge visée est déjà >= 95
constexpr int NightPrice = 80;
constexpr int BeachPrice = 100;
constexpr int SnowPrice = 100;
constexpr int CandyPrice = 120;
constexpr int SpacePrice = 150;

// --- Mode démo -------------------------------------------------------------------------------
inline constexpr std::array<float, 4> DemoTimeScales = {1.f, 5.f, 20.f, 100.f};
constexpr float DemoSmallTimeStep = 10.f;      // flèches gauche / droite : -/+ 10 s
constexpr float DemoBigTimeStep = 60.f;        // flèches bas / haut : -/+ 60 s
constexpr float DemoNeedStep = 10.f;           // F / P / B : +10 (Maj : -10)
constexpr float DemoHighNeeds = 100.f;         // I
constexpr float DemoMidNeeds = 50.f;           // M
constexpr float DemoLowNeeds = 10.f;           // C
constexpr int DemoCoinsStep = 100;             // G : +100 (Maj : -100)

// --- Affichage et animations -----------------------------------------------------------------
constexpr float FrameTime = 0.22f;             // durée d'une image d'animation
constexpr float ReactionDuration = 1.3f;       // réaction à une action (manger, se laver...)
constexpr float EvolutionFlashDuration = 1.6f;
constexpr float LungeInterval = 4.5f;          // une patate agressive bondit toutes les 4,5 s...
constexpr float LungeDuration = 0.7f;          // ... pendant 0,7 s
constexpr float MessageDuration = 3.5f;        // durée d'affichage d'un message
constexpr float WalkSpeed = 28.f;              // pixels écran par seconde quand elle se promène

// --- Sauvegarde ------------------------------------------------------------------------------
constexpr float AutosaveInterval = 20.f;       // secondes réelles entre deux sauvegardes
constexpr const char* SaveFileName = "partie.sav";

// --- Divers ----------------------------------------------------------------------------------
constexpr std::size_t MaxNameLength = 12;
constexpr const char* DefaultName = "Cesichi";

}  // namespace cfg
