// Les écrans à boutons : menu principal, sauvegarde, règles, paramètres, pause, questions Oui / Non
// et choix du mini-jeu. Cette classe ne fait QUE de l'affichage et de la lecture des clics / touches :
// elle renvoie un MenuChoice et c'est Game qui décide quoi faire (comme pour UIAction).
#pragma once

#include <SFML/Graphics.hpp>
#include <string>

#include "actions/MiniGameKind.hpp"
#include "save/Settings.hpp"
#include "ui/Menu.hpp"

enum class MenuPage {
    None,           // pas de menu : on est dans le jeu
    Main,           // menu principal
    Save,           // sauvegarde : charger / sauvegarder / supprimer
    Rules,          // les règles, en plusieurs pages
    Settings,       // paramètres
    ConfirmNew,     // « Écraser la partie ? »
    ConfirmDelete,  // « Supprimer la sauvegarde ? »
    ConfirmQuit,    // « Quitter sans sauvegarder ? »
    Pause,          // pause en cours de partie
    GameSelect      // choix du mini-jeu
};

enum class MenuChoice {
    None,
    Continue, NewGame, OpenSave, OpenRules, OpenSettings, Quit,   // menu principal
    Back,                                                          // « Retour » (ou Échap)
    LoadSave, SaveNow, DeleteSave,                                 // sauvegarde
    ToggleFullscreen, ToggleVsync, ToggleAutosave,                 // paramètres
    Resume, ToMenu,                                                // pause
    Yes, No,                                                       // questions
    PlayGame                                                       // mini-jeu choisi : voir MenuScreens::getChosenGame()
};

// Résumé d'une sauvegarde, affiché sur la page « Sauvegarde ».
struct SaveSummary {
    bool exists = false;          // une partie avec un monstre est sauvegardée
    std::string name;
    std::string stageLine;        // « Ado - forme favorable »
    float age = 0.f;              // secondes de jeu
    int coins = 0;
    int itemCount = 0;            // achats (accessoires, thèmes)
};

// Tout ce que les menus ont besoin de savoir pour s'afficher (rempli par Game à chaque image).
struct MenuContext {
    bool sessionActive = false;   // un monstre vivant est en mémoire (on peut reprendre / sauvegarder)
    SaveSummary save;
    Settings settings;
    std::string saveDirectory;
    int coinMultiplier = 1;       // 2 pendant le trèfle (sert à afficher les gains possibles)
    bool saveFailed = false;      // la dernière écriture sur le disque a échoué
};

class MenuScreens {
public:
    MenuScreens();

    // Appelée quand on ouvre une page : remet le choix sur le premier bouton (ou « Non » pour les questions).
    // keepSelection : on REVIENT sur une page (bouton Retour) : le choix reste là où il était.
    void enter(MenuPage page, bool keepSelection = false);

    // Clic, survol, flèches, Entrée, Échap... Renvoie None tant que rien n'est validé.
    // Les coordonnées de la souris doivent déjà être celles du jeu (960 x 600).
    MenuChoice handleEvent(MenuPage page, const sf::Event& event, const MenuContext& ctx);

    void draw(sf::RenderTarget& target, MenuPage page, const MenuContext& ctx, float time);

    MiniGameKind getChosenGame() const { return chosenGame; }
    int getRulesPage() const { return rulesPage; }          // 0..3 (page des règles affichée)

private:
    void rebuild(MenuPage page, const MenuContext& ctx);
    MenuList& listFor(MenuPage page);
    void drawMain(sf::RenderTarget& target, const MenuContext& ctx, float time);
    void drawSave(sf::RenderTarget& target, const MenuContext& ctx, float time);
    void drawRules(sf::RenderTarget& target, float time);
    void drawSettings(sf::RenderTarget& target, const MenuContext& ctx, float time);
    void drawConfirm(sf::RenderTarget& target, MenuPage page, float time);
    void drawPause(sf::RenderTarget& target, const MenuContext& ctx, float time);
    void drawGameSelect(sf::RenderTarget& target, float time);

    MenuList mainList, saveList, rulesList, settingsList, confirmList, pauseList, gameList;
    int rulesPage = 0;
    MiniGameKind chosenGame = MiniGameKind::RockPaperScissors;
};
