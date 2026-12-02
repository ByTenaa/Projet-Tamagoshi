// ============================================================================
//  Config.hpp : TOUTES les constantes d'équilibrage du jeu au même endroit.
//  Pour régler le jeu (vitesse de dégradation des besoins, dates d'évolution,
//  seuils...) on ne touche qu'à ce fichier.
// ============================================================================
#pragma once

#include <array>
#include <vector>

namespace cfg {

// --- Fenêtre ----------------------------------------------------------------
constexpr unsigned WindowWidth = 960;
constexpr unsigned WindowHeight = 600;
constexpr const char* WindowTitle = "Cesichi - animal virtuel";
constexpr float PixelScale = 5.f;      // les sprites "logiques" sont agrandis x5
constexpr float MaxFrameDt = 0.1f;     // un trop grand dt (fenêtre déplacée...) est coupé

// --- Besoins (énoncé §4, diagramme 02/03) ------------------------------------
constexpr float NeedMax = 100.f;
constexpr float AlmostFullThreshold = 80.f;   // jauge "presque pleine"  : valeur >= 80
constexpr float AlmostEmptyThreshold = 20.f;  // jauge "presque vide"    : valeur <= 20
constexpr float InitialNeed = 85.f;           // valeur de départ des 3 jauges

// Pertes par seconde DE JEU (donc accélérées par le mode démo).
constexpr float HungerDecayPerSecond = 0.55f;
constexpr float CleanlinessDecayPerSecond = 0.35f;
constexpr float HappinessDecayPerSecond = 0.45f;

// --- Actions du joueur (énoncé §5) --------------------------------------------
constexpr float FeedHungerGain = 30.f;        // nourrir : faim +30 ...
constexpr float FeedHappinessGain = 4.f;      // ... et un peu de bonheur
constexpr int FeedCost = 5;                   // nourrir coûte des pièces
constexpr float CleanCleanlinessGain = 35.f;  // nettoyer : propreté +35
constexpr float PlayHappinessWin = 35.f;      // mini-jeu gagné
constexpr float PlayHappinessDraw = 22.f;     // mini-jeu nul
constexpr float PlayHappinessLose = 12.f;     // mini-jeu perdu (on s'est quand même amusé)
constexpr float PlayHungerCost = 6.f;         // jouer fatigue : un peu de faim ...
constexpr float PlayCleanlinessCost = 8.f;    // ... et on se salit

// --- Évolution (énoncé §8, diagramme 04/05) ------------------------------------
// Échéances en secondes de jeu : Bébé -> Ado à 2 min, Ado -> Adulte à 5 min.
inline const std::vector<float> EvolutionDeadlines = {120.f, 300.f};
constexpr float FavorableScore = 65.f;        // score >= 65  -> forme favorable
constexpr float UnfavorableScore = 35.f;      // score <  35  -> forme défavorable
                                              // sinon        -> forme neutre

// --- Mode démo (énoncé §9) ------------------------------------------------------
inline constexpr std::array<float, 4> DemoTimeScales = {1.f, 5.f, 20.f, 100.f};
constexpr float DemoNeedStep = 10.f;          // un appui = +/- 10 sur une jauge
constexpr float DemoSmallTimeStep = 10.f;     // fleches gauche/droite : +/- 10 s
constexpr float DemoBigTimeStep = 60.f;       // fleches haut/bas      : +/- 60 s

// --- Animations -----------------------------------------------------------------
constexpr float FrameTime = 0.22f;            // durée d'une image d'animation
constexpr float ReactionDuration = 1.3f;      // durée de la réaction à une action
constexpr float EvolutionFlashDuration = 1.6f;

// --- Économie : les pièces ---------------------------------------------------------
constexpr int StartingCoins = 30;
// Gain de base d'un mini-jeu selon le résultat ; multiplié par le facteur du jeu (voir ActionController::reward).
constexpr int CoinsWin = 10;
constexpr int CoinsDraw = 5;
constexpr int CoinsLose = 2;
// Facteur de gain par mini-jeu, dans l'ordre de MiniGameKind : Chifoumi, Attrape-pommes, Memory, Écho.
inline constexpr std::array<float, 4> MiniGameCoinFactor = {1.f, 1.2f, 1.5f, 1.5f};
// Pièces offertes à chaque évolution (selon la forme obtenue).
constexpr int EvolutionCoinsNeutral = 25;
constexpr int EvolutionCoinsFavorable = 40;
constexpr int EvolutionCoinsUnfavorable = 10;
constexpr int DemoCoinsStep = 100;            // mode démo : touche G = +100 pièces

// --- Boutique : effets des boosts ---------------------------------------------------
constexpr float FeastHungerGain = 60.f;       // Festin royal
constexpr float BathCleanlinessGain = 60.f;   // Bain moussant
constexpr float PartyHappinessGain = 60.f;    // Grande fête
constexpr float BoostUselessAbove = 95.f;     // inutile d'acheter un boost pour une jauge déjà (presque) pleine
constexpr float SlowDecayFactor = 0.5f;       // Potion de lenteur : les jauges baissent 2 fois moins vite ...
constexpr float SlowDecayDuration = 180.f;    // ... pendant 3 minutes de temps de jeu
constexpr float LuckyDuration = 180.f;        // Trèfle : pièces x2 pendant 3 minutes de temps de jeu

// --- Agressivité (faim) -------------------------------------------------------------
constexpr float BitePenalty = 4.f;            // un monstre affamé qu'on dérange mord : bonheur -4
constexpr float PokeCooldown = 1.2f;          // délai entre deux "dérangements" (secondes réelles)
constexpr float LungeInterval = 4.5f;         // un monstre affamé fait un bond menaçant toutes les ~4,5 s
constexpr float LungeDuration = 0.7f;

// --- Sauvegarde ----------------------------------------------------------------------
constexpr float AutosaveInterval = 20.f;      // secondes réelles entre deux sauvegardes automatiques

// --- Divers ---------------------------------------------------------------------
constexpr std::size_t MaxNameLength = 12;
constexpr const char* DefaultName = "Cesichi";

}  // namespace cfg
