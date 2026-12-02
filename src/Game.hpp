// La classe Game : elle POSSÈDE tout et fait tourner la boucle principale
//     handleEvents  ->  update  ->  render
// (énoncé §11, diagramme 01)
//
// Extension (menus, boutique, sauvegarde, plein écran) : Game reste le chef d'orchestre. Les écrans
// (MenuScreens, ShopScreen) ne font qu'afficher et renvoyer ce que le joueur a choisi ; c'est Game
// qui applique : achats via Shop, écriture disque via SaveManager, gains de pièces, etc.
#pragma once

#include <SFML/Graphics.hpp>
#include <memory>
#include <string>

#include "actions/ActionController.hpp"
#include "actions/MiniGame.hpp"
#include "demo/DemoMode.hpp"
#include "economy/Wallet.hpp"
#include "model/Creature.hpp"
#include "save/SaveManager.hpp"
#include "shop/ActiveBoosts.hpp"
#include "shop/Inventory.hpp"
#include "shop/Shop.hpp"
#include "time/EvolutionManager.hpp"
#include "time/GameClock.hpp"
#include "ui/MenuScreens.hpp"
#include "ui/ShopScreen.hpp"
#include "ui/UI.hpp"

class Game {
public:
    Game();
    void run();                       // boucle principale : tourne jusqu'à la fermeture de la fenêtre

private:
    // Les trois temps de la boucle
    void handleEvents();              // clavier / souris
    void update(float realDt);        // logique du jeu
    void render();                    // dessin

    // Écrans : le menu principal, la saisie du nom, la partie, le game over
    enum class Screen { Menu, NameEntry, Playing, GameOver };
    void handleMenuEvent(const sf::Event& event);
    void handleNameEvent(const sf::Event& event);
    void handlePlayingEvent(const sf::Event& event);
    void handleMenuChoice(MenuChoice choice);
    void handleShopCommand(ShopScreen::Command command);
    void openPage(MenuPage newPage, bool keepSelection = false);   // keepSelection : retour en arrière
    bool isPaused() const { return shopOpen || page != MenuPage::None; }   // menus et boutique : le temps s'arrête

    // Actions du joueur
    void performAction(UIAction action);
    void finishMiniGame();
    void activateShopItem();
    void notifyEvolutionIfAny();

    // Début et fin de partie
    void beginNewGame(bool fullReset);   // fullReset : repart de zéro (pièces et achats compris)
    void startPlaying();                 // le nom est choisi : la partie commence
    void adoptAnother();                 // après un game over : nouveau monstre, on garde pièces et achats
    bool loadGame();
    void quit();

    // Sauvegarde
    SaveData makeSaveData() const;
    void applySaveData(const SaveData& data);
    bool saveGame();
    void refreshSaveSummary();
    MenuContext menuContext() const;

    // Fenêtre : plein écran, synchro verticale, image 960 x 600 qui garde ses proportions
    void createWindow();
    void setFullscreen(bool on);
    void applyVsync();
    void updateView();
    void remapMouse(sf::Event& event) const;

    // Ce que l'interface doit afficher selon l'écran
    const Creature& shownCreature() const;
    HudData currentHud() const;
    SceneLayout currentLayout() const;

    // --- Les objets du jeu (ordre = ordre de construction) ---
    SaveManager saveManager;          // avant la fenêtre : les paramètres décident du plein écran
    Settings settings;
    sf::RenderWindow window;
    sf::View view;                    // zone de 960 x 600 (barres noires en plein écran si besoin)
    GameClock clock;                  // temps de jeu
    Creature creature;                // le modèle
    Creature hatchling;               // le petit monstre montré au menu et à la saisie du nom
    EvolutionManager evolution;       // échéances et formes
    ActionController actions;         // nourrir / nettoyer / jouer / déranger
    Wallet wallet;                    // les pièces
    Inventory inventory;              // achats, accessoires portés, décor
    ActiveBoosts boosts;              // potion de lenteur, trèfle
    std::unique_ptr<MiniGame> miniGame;   // partie en cours (0..1)
    DemoMode demo;                    // outils de test
    UI ui;                            // affichage de la partie
    MenuScreens menus;                // menu principal, pause, règles, paramètres...
    ShopScreen shopScreen;            // la boutique

    Screen screen = Screen::Menu;
    MenuPage page = MenuPage::Main;   // page de menu ouverte (None = pas de menu)
    MenuPage returnPage = MenuPage::Main;   // où revenir depuis « Règles » ou « Paramètres »
    bool shopOpen = false;
    bool sessionActive = false;       // un monstre vivant est en mémoire
    bool pendingFullReset = false;    // « Nouvelle partie » confirmée : on efface pièces et achats au départ
    bool saveFailed = false;          // la dernière écriture a échoué
    SaveSummary saveSummary;          // ce que contient le fichier de sauvegarde (pour la page Sauvegarde)

    sf::String nameBuffer;            // nom en cours de saisie
    EvolutionStage lastStage = EvolutionStage::Baby;   // pour détecter une évolution
    EvolutionForm lastForm = EvolutionForm::Neutral;
    bool wasAggressive = false;       // pour prévenir le joueur quand le monstre devient agressif
    float pokeCooldown = 0.f;
    float autosaveTimer = 0.f;
    float uiTime = 0.f;               // temps réel, pour les animations des menus
};
