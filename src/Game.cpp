#include "Game.hpp"

#include <algorithm>
#include <cmath>

#include "ui/Resources.hpp"

namespace {

constexpr float LogicalW = static_cast<float>(cfg::WindowWidth);
constexpr float LogicalH = static_cast<float>(cfg::WindowHeight);

// Convertit la saisie (UTF-32 de SFML) en std::string UTF-8.
std::string toUtf8(const sf::String& s) {
    const auto u8 = s.toUtf8();
    return std::string(u8.begin(), u8.end());
}

// Pareil, sans les espaces au début et à la fin.
std::string toUtf8Trimmed(const sf::String& s) {
    const std::string out = toUtf8(s);
    const auto first = out.find_first_not_of(' ');
    if (first == std::string::npos) return "";
    return out.substr(first, out.find_last_not_of(' ') - first + 1);
}

int evolutionCoins(EvolutionForm form) {
    switch (form) {
        case EvolutionForm::Favorable: return cfg::EvolutionCoinsFavorable;
        case EvolutionForm::Unfavorable: return cfg::EvolutionCoinsUnfavorable;
        case EvolutionForm::Neutral: break;
    }
    return cfg::EvolutionCoinsNeutral;
}

}  // namespace

Game::Game()
    : saveManager(),
      settings(saveManager.loadSettings()),
      creature(cfg::DefaultName),
      hatchling(cfg::DefaultName),
      wallet(cfg::StartingCoins) {
    createWindow();

    // S'il y a une partie sauvegardée, on la charge tout de suite : le menu montre alors le vrai monstre,
    // et « Continuer » reprend exactement là où on s'était arrêté.
    SaveData data;
    if (saveManager.load(data)) applySaveData(data);
    refreshSaveSummary();
    lastStage = creature.getStage();
    lastForm = creature.getForm();
}

// ---------------------------------------------------------------------------------------------
//  Fenêtre
// ---------------------------------------------------------------------------------------------

void Game::createWindow() {
    auto make = [&](bool fullscreen) {
        const sf::VideoMode mode = fullscreen ? sf::VideoMode::getDesktopMode() : sf::VideoMode(cfg::WindowWidth, cfg::WindowHeight);
        const sf::Uint32 style = fullscreen ? sf::Style::Fullscreen : (sf::Style::Titlebar | sf::Style::Close);
        window.create(mode, cfg::WindowTitle, style);
    };
    make(settings.fullscreen);
    if (!window.isOpen() && settings.fullscreen) {   // plein écran impossible sur cette machine : on reste en fenêtre
        settings.fullscreen = false;
        make(false);
    }

    sf::Image icon;
    if (icon.loadFromFile(Resources::path("ui/icon.png"))) {
        window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
    }
    applyVsync();
    updateView();
}

void Game::setFullscreen(bool on) {
    settings.fullscreen = on;
    createWindow();                      // une fenêtre SFML change de mode en étant recréée
    saveManager.saveSettings(settings);
}

void Game::applyVsync() {
    window.setVerticalSyncEnabled(settings.vsync);
    window.setFramerateLimit(settings.vsync ? 0 : 60);
}

// Le jeu est dessiné dans un repère fixe de 960 x 600. En plein écran (ou si la fenêtre change de forme),
// on agrandit sans déformer : le surplus devient des barres noires.
void Game::updateView() {
    const sf::Vector2u size = window.getSize();
    if (size.x == 0 || size.y == 0) return;
    const float scale = std::min(static_cast<float>(size.x) / LogicalW, static_cast<float>(size.y) / LogicalH);
    const float vw = LogicalW * scale / static_cast<float>(size.x);
    const float vh = LogicalH * scale / static_cast<float>(size.y);
    view.reset(sf::FloatRect(0.f, 0.f, LogicalW, LogicalH));
    view.setViewport(sf::FloatRect((1.f - vw) / 2.f, (1.f - vh) / 2.f, vw, vh));
    window.setView(view);
}

// Les positions de la souris arrivent en pixels de fenêtre : on les remet dans le repère 960 x 600 du jeu,
// pour que les boutons, les mini-jeux et les menus n'aient jamais à se soucier du plein écran.
void Game::remapMouse(sf::Event& event) const {
    auto map = [&](int& x, int& y) {
        const sf::Vector2f p = window.mapPixelToCoords({x, y}, view);
        x = static_cast<int>(std::lround(p.x));
        y = static_cast<int>(std::lround(p.y));
    };
    switch (event.type) {
        case sf::Event::MouseMoved: map(event.mouseMove.x, event.mouseMove.y); break;
        case sf::Event::MouseButtonPressed:
        case sf::Event::MouseButtonReleased: map(event.mouseButton.x, event.mouseButton.y); break;
        case sf::Event::MouseWheelScrolled: map(event.mouseWheelScroll.x, event.mouseWheelScroll.y); break;
        default: break;
    }
}

// ---------------------------------------------------------------------------------------------
//  Boucle principale
// ---------------------------------------------------------------------------------------------

void Game::run() {
    sf::Clock frameClock;
    while (window.isOpen()) {
        // Temps RÉEL écoulé depuis la dernière image (coupé pour éviter les gros sauts).
        const float dt = std::min(frameClock.restart().asSeconds(), cfg::MaxFrameDt);
        handleEvents();
        if (!window.isOpen()) break;
        update(dt);
        render();
    }
}

// ---------------------------------------------------------------------------------------------
//  1) Événements
// ---------------------------------------------------------------------------------------------

void Game::handleEvents() {
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            quit();
            return;
        }
        if (event.type == sf::Event::Resized) {
            updateView();
            continue;
        }
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::F11) {   // plein écran : partout
            setFullscreen(!settings.fullscreen);
            return;                                  // la fenêtre vient d'être recréée : on repart d'une file propre
        }
        remapMouse(event);

        switch (screen) {
            case Screen::Menu: handleMenuEvent(event); break;
            case Screen::NameEntry: handleNameEvent(event); break;
            case Screen::Playing: handlePlayingEvent(event); break;
            case Screen::GameOver:
                if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Enter) adoptAnother();
                    else if (event.key.code == sf::Keyboard::Escape) {
                        screen = Screen::Menu;
                        openPage(MenuPage::Main);
                    }
                }
                break;
        }
        if (!window.isOpen()) return;
    }
}

void Game::handleMenuEvent(const sf::Event& event) {
    handleMenuChoice(menus.handleEvent(page, event, menuContext()));
}

void Game::handleNameEvent(const sf::Event& event) {
    if (event.type == sf::Event::TextEntered) {
        const sf::Uint32 c = event.text.unicode;
        if (c == 8) {                                                       // retour arrière
            if (nameBuffer.getSize() > 0) nameBuffer.erase(nameBuffer.getSize() - 1);
        } else if (nameBuffer.getSize() < cfg::MaxNameLength &&
                   ((c >= 32 && c < 127) || (c >= 192 && c <= 255))) {      // lettres, chiffres, accents
            nameBuffer += c;
        }
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Enter) startPlaying();
        else if (event.key.code == sf::Keyboard::Escape) {                  // on renonce : retour au menu
            pendingFullReset = false;
            screen = Screen::Menu;
            openPage(MenuPage::Main);
        }
    }
}

void Game::handlePlayingEvent(const sf::Event& event) {
    if (shopOpen) {
        handleShopCommand(shopScreen.handleEvent(event));
    } else if (page != MenuPage::None) {
        handleMenuChoice(menus.handleEvent(page, event, menuContext()));
    } else if (miniGame) {
        // Pendant un mini-jeu, toutes les entrées vont au mini-jeu... sauf Échap : on abandonne.
        if (event.type == sf::Event::KeyPressed && event.key.code == sf::Keyboard::Escape) {
            miniGame.reset();
            ui.showMessage("Partie abandonnée : ni gain, ni perte.", 2.5f);
        } else {
            miniGame->handleEvent(event);
        }
    } else {
        demo.handleEvent(event, clock, creature, evolution, wallet);   // F1 / Tab, puis les touches de test
        performAction(ui.handleEvent(event));                          // clics et raccourcis N / L / J / S / Échap
    }
}

void Game::openPage(MenuPage newPage, bool keepSelection) {
    page = newPage;
    menus.enter(newPage, keepSelection);
}

void Game::handleMenuChoice(MenuChoice choice) {
    if (choice == MenuChoice::None) return;
    const bool inGame = screen == Screen::Playing;

    switch (choice) {
        // --- menu principal ---
        case MenuChoice::Continue:
            if (sessionActive || loadGame()) {
                screen = Screen::Playing;
                page = MenuPage::None;
                lastStage = creature.getStage();
                lastForm = creature.getForm();
            }
            break;
        case MenuChoice::NewGame:
            if (sessionActive || saveManager.saveExists()) openPage(MenuPage::ConfirmNew);
            else beginNewGame(false);
            break;
        case MenuChoice::OpenSave:
            refreshSaveSummary();
            openPage(MenuPage::Save);
            break;
        case MenuChoice::OpenRules:
            returnPage = inGame ? MenuPage::Pause : MenuPage::Main;
            openPage(MenuPage::Rules);
            break;
        case MenuChoice::OpenSettings:
            returnPage = inGame ? MenuPage::Pause : MenuPage::Main;
            openPage(MenuPage::Settings);
            break;
        case MenuChoice::Quit:
            if (inGame && !settings.autosave) openPage(MenuPage::ConfirmQuit);
            else quit();
            break;

        // --- retour / questions ---
        case MenuChoice::Back:
            if (page == MenuPage::GameSelect) page = MenuPage::None;
            else openPage(page == MenuPage::Rules || page == MenuPage::Settings ? returnPage : MenuPage::Main, true);
            break;
        case MenuChoice::Yes:
            if (page == MenuPage::ConfirmNew) {
                beginNewGame(true);
            } else if (page == MenuPage::ConfirmDelete) {
                saveManager.erase();
                refreshSaveSummary();
                ui.showMessage("Sauvegarde supprimée.", 2.5f);
                openPage(MenuPage::Save, true);
            } else if (page == MenuPage::ConfirmQuit) {
                window.close();
            }
            break;
        case MenuChoice::No:
            openPage(page == MenuPage::ConfirmDelete ? MenuPage::Save : (page == MenuPage::ConfirmQuit ? MenuPage::Pause : MenuPage::Main),
                     true);
            break;

        // --- sauvegarde ---
        case MenuChoice::LoadSave:
            if (loadGame()) {
                screen = Screen::Playing;
                page = MenuPage::None;
            }
            break;
        case MenuChoice::SaveNow:
            if (saveGame()) ui.showMessage("Partie sauvegardée !", 2.5f);
            else ui.showMessage("Échec de la sauvegarde sur le disque.", 3.5f);
            break;
        case MenuChoice::DeleteSave:
            openPage(MenuPage::ConfirmDelete);
            break;

        // --- paramètres ---
        case MenuChoice::ToggleFullscreen: setFullscreen(!settings.fullscreen); break;
        case MenuChoice::ToggleVsync:
            settings.vsync = !settings.vsync;
            applyVsync();
            saveManager.saveSettings(settings);
            break;
        case MenuChoice::ToggleAutosave:
            settings.autosave = !settings.autosave;
            saveManager.saveSettings(settings);
            break;

        // --- pause ---
        case MenuChoice::Resume: page = MenuPage::None; break;
        case MenuChoice::ToMenu:
            if (settings.autosave) saveGame();
            miniGame.reset();
            screen = Screen::Menu;
            openPage(MenuPage::Main);
            break;

        // --- choix du mini-jeu ---
        case MenuChoice::PlayGame:
            page = MenuPage::None;
            miniGame = actions.startPlay(menus.getChosenGame());   // le mini-jeu démarre ; update() surveille sa fin
            break;
        case MenuChoice::None: break;
    }
}

void Game::handleShopCommand(ShopScreen::Command command) {
    switch (command) {
        case ShopScreen::Command::Close: shopOpen = false; break;
        case ShopScreen::Command::Activate: activateShopItem(); break;
        case ShopScreen::Command::None: break;
    }
}

// Acheter l'objet choisi, ou (s'il est déjà à nous) le porter / l'enlever / l'appliquer.
void Game::activateShopItem() {
    const ShopItem* item = shopScreen.getSelected();
    if (!item) return;

    if (item->category != ItemCategory::Boost && inventory.owns(item->id)) {
        if (!Shop::toggle(item->id, inventory)) return;
        if (item->category == ItemCategory::Accessory)
            shopScreen.setStatus(item->name + (inventory.isEquipped(item->id) ? " : porté !" : " : retiré."), true);
        else
            shopScreen.setStatus("Décor : " + item->name, true);
    } else {
        const PurchaseResult result = Shop::buy(item->id, wallet, inventory, creature, boosts);
        shopScreen.setStatus(toMessage(result, item->name), result == PurchaseResult::Ok);
        if (result == PurchaseResult::Ok && settings.autosave) saveGame();
        return;
    }
    if (settings.autosave) saveGame();
}

void Game::performAction(UIAction action) {
    switch (action) {
        case UIAction::OpenMenu: openPage(MenuPage::Pause); return;
        case UIAction::OpenShop:
            shopOpen = true;
            shopScreen.open();
            return;
        default: break;
    }
    if (creature.isDead()) return;
    switch (action) {
        case UIAction::Feed:
            if (!wallet.spend(cfg::FeedCost)) {
                ui.showMessage("Pas assez de pièces ! Un repas coûte " + std::to_string(cfg::FeedCost) +
                               " pièces : gagne-en avec Jouer.", 3.f);
                break;
            }
            actions.feed(creature);
            ui.onAction(action);
            break;
        case UIAction::Clean:
            actions.clean(creature);
            ui.onAction(action);
            break;
        case UIAction::Play:
            openPage(MenuPage::GameSelect);      // le joueur choisit son mini-jeu
            break;
        case UIAction::Poke:
            if (pokeCooldown <= 0.f) {
                pokeCooldown = cfg::PokeCooldown;
                ui.onPoke(actions.poke(creature), ui.getLastClick());
            }
            break;
        case UIAction::None:
        case UIAction::OpenShop:
        case UIAction::OpenMenu:
            break;
    }
}

// ---------------------------------------------------------------------------------------------
//  2) Mise à jour
// ---------------------------------------------------------------------------------------------

void Game::update(float realDt) {
    uiTime += realDt;
    // L'interface (animations) vit toujours en temps réel : menus, boutique et pause compris.
    ui.setLayout(currentLayout());
    ui.setHud(currentHud());
    ui.update(realDt, shownCreature());
    shopScreen.update(realDt);
    if (pokeCooldown > 0.f) pokeCooldown -= realDt;

    if (screen != Screen::Playing) return;
    ui.setActionsEnabled(!miniGame && !creature.isDead() && !isPaused());
    if (isPaused()) return;            // menus et boutique : le temps de jeu est suspendu

    // Le temps de JEU = temps réel x vitesse (1 en jeu normal, jusqu'à 100 en mode démo).
    const float gameDt = clock.update(realDt);

    creature.update(gameDt, boosts.getDecayFactor());          // les besoins baissent, les états sont recalculés
    boosts.update(gameDt);
    evolution.update(creature, clock.getGameTime());           // échéance atteinte ? -> évolution
    notifyEvolutionIfAny();

    if (miniGame) {
        miniGame->update(realDt);
        if (miniGame->isFinished()) finishMiniGame();
    }

    ui.setNextEvolution(evolution.hasNextDeadline() ? std::max(0.f, evolution.getNextDeadline() - clock.getGameTime())
                                                    : -1.f);
    ui.setActionsEnabled(!miniGame && !creature.isDead());

    // Le monstre affamé devient agressif : on prévient le joueur une fois.
    const bool aggressive = ui.isCreatureAggressive();
    if (aggressive && !wasAggressive) ui.showMessage("Elle a faim... et elle devient agressive !", 3.f);
    wasAggressive = aggressive;

    // Sauvegarde automatique : régulièrement, et aux moments importants (évolution, achat, fin de mini-jeu).
    autosaveTimer += realDt;
    if (autosaveTimer >= cfg::AutosaveInterval) {
        autosaveTimer = 0.f;
        if (settings.autosave) saveGame();
    }

    // BONUS : les 3 jauges à zéro = la créature meurt (sauf en mode démo, qui sert à tester).
    if (creature.isDead() && !demo.isActive()) {
        miniGame.reset();
        sessionActive = false;
        screen = Screen::GameOver;
        if (settings.autosave) saveGame();     // on garde les pièces et les achats, mais plus de monstre à reprendre
    }
}

void Game::finishMiniGame() {
    const MiniGameKind kind = miniGame->getKind();
    const MiniGameResult result = miniGame->getResult();
    actions.endPlay(creature, result);          // le résultat modifie le bonheur

    const int multiplier = boosts.getCoinMultiplier();
    const int coins = ActionController::reward(kind, result) * multiplier;
    wallet.add(coins);

    ui.onAction(UIAction::Play);
    ui.onCoins(coins);
    ui.showMessage("+" + std::to_string(coins) + " pièces" + (multiplier > 1 ? "  (trèfle x2 !)" : ""), 3.f);
    miniGame.reset();
    if (settings.autosave) saveGame();
}

// Compare le stade/forme avec ceux de l'image précédente. Si le stade a AVANCÉ, la créature vient
// d'évoluer et gagne des pièces. (Si le stade a reculé, c'est que le mode démo a réinitialisé la créature : pas de fête !)
void Game::notifyEvolutionIfAny() {
    if (creature.getStage() != lastStage || creature.getForm() != lastForm) {
        if (static_cast<int>(creature.getStage()) > static_cast<int>(lastStage)) {
            const int coins = evolutionCoins(creature.getForm());
            wallet.add(coins);
            ui.onEvolution(creature, coins);
            if (settings.autosave) saveGame();
        }
        lastStage = creature.getStage();
        lastForm = creature.getForm();
    }
}

// ---------------------------------------------------------------------------------------------
//  Début, reprise et fin de partie
// ---------------------------------------------------------------------------------------------

void Game::beginNewGame(bool fullReset) {
    pendingFullReset = fullReset;
    nameBuffer.clear();
    hatchling = Creature(cfg::DefaultName);
    screen = Screen::NameEntry;
    page = MenuPage::None;
}

void Game::adoptAnother() { beginNewGame(false); }

void Game::startPlaying() {
    std::string name = toUtf8Trimmed(nameBuffer);
    if (name.empty()) name = cfg::DefaultName;

    creature = Creature(name);
    clock.setGameTime(0.f);
    clock.setTimeScale(1.f);
    evolution.reset();
    boosts.clear();
    if (pendingFullReset) {
        wallet.setCoins(cfg::StartingCoins);
        inventory.reset();
    }
    pendingFullReset = false;

    miniGame.reset();
    sessionActive = true;
    shopOpen = false;
    page = MenuPage::None;
    lastStage = creature.getStage();
    lastForm = creature.getForm();
    wasAggressive = false;
    autosaveTimer = 0.f;
    screen = Screen::Playing;
    if (settings.autosave) saveGame();
    ui.showMessage("Prends soin de " + name + " !", 3.f);
}

bool Game::loadGame() {
    SaveData data;
    if (!saveManager.load(data) || !data.hasCreature) {
        ui.showMessage("Aucune sauvegarde à charger.", 2.5f);
        return false;
    }
    applySaveData(data);
    miniGame.reset();
    shopOpen = false;
    lastStage = creature.getStage();
    lastForm = creature.getForm();
    wasAggressive = false;
    autosaveTimer = 0.f;
    ui.showMessage("Partie chargée : " + creature.getName(), 2.5f);
    return true;
}

void Game::quit() {
    if (settings.autosave && sessionActive) saveGame();
    window.close();
}

// ---------------------------------------------------------------------------------------------
//  Sauvegarde
// ---------------------------------------------------------------------------------------------

SaveData Game::makeSaveData() const {
    SaveData d;
    d.coins = wallet.getCoins();
    d.owned = inventory.getOwned();
    d.equipped = inventory.getEquipped();
    d.theme = inventory.getTheme();

    d.hasCreature = sessionActive && !creature.isDead();
    if (d.hasCreature) {
        d.name = creature.getName();
        d.hunger = creature.getHunger().getValue();
        d.cleanliness = creature.getCleanliness().getValue();
        d.happiness = creature.getHappiness().getValue();
        d.age = creature.getAge();
        d.gameTime = clock.getGameTime();
        d.stage = static_cast<int>(creature.getStage());
        d.form = static_cast<int>(creature.getForm());
        d.nextDeadline = evolution.getNextDeadlineIndex();
        d.slowLeft = boosts.getSlowRemaining();
        d.luckyLeft = boosts.getLuckyRemaining();
    }
    return d;
}

void Game::applySaveData(const SaveData& d) {
    wallet.setCoins(d.coins);
    inventory.restore(d.owned, d.equipped, d.theme);
    if (!d.hasCreature) return;                  // profil seul : le monstre est mort, on garde pièces et achats

    creature = Creature(d.name);
    creature.getHunger().setValue(d.hunger);
    creature.getCleanliness().setValue(d.cleanliness);
    creature.getHappiness().setValue(d.happiness);
    creature.setAge(d.age);
    creature.evolveTo(static_cast<EvolutionStage>(d.stage), static_cast<EvolutionForm>(d.form));
    creature.update(0.f);                        // recalcule les états sans faire passer le temps

    clock.setGameTime(d.gameTime);
    clock.setTimeScale(1.f);
    evolution.reset();
    evolution.setNextDeadlineIndex(d.nextDeadline);
    boosts.set(d.slowLeft, d.luckyLeft);
    sessionActive = true;
}

bool Game::saveGame() {
    saveFailed = !saveManager.save(makeSaveData());
    refreshSaveSummary();
    return !saveFailed;
}

void Game::refreshSaveSummary() {
    saveSummary = SaveSummary{};
    SaveData d;
    if (!saveManager.load(d) || !d.hasCreature) return;
    saveSummary.exists = true;
    saveSummary.name = d.name;
    saveSummary.stageLine = toString(static_cast<EvolutionStage>(d.stage));
    if (static_cast<EvolutionStage>(d.stage) != EvolutionStage::Baby)
        saveSummary.stageLine += " - forme " + toString(static_cast<EvolutionForm>(d.form));
    saveSummary.age = d.age;
    saveSummary.coins = d.coins;
    saveSummary.itemCount = static_cast<int>(d.owned.size()) - 1;      // la prairie est offerte
    if (saveSummary.itemCount < 0) saveSummary.itemCount = 0;
}

MenuContext Game::menuContext() const {
    MenuContext c;
    c.sessionActive = sessionActive;
    c.save = saveSummary;
    c.settings = settings;
    c.saveDirectory = saveManager.getDirectory().string();
    c.coinMultiplier = boosts.getCoinMultiplier();
    c.saveFailed = saveFailed;
    return c;
}

// ---------------------------------------------------------------------------------------------
//  Ce que l'interface affiche
// ---------------------------------------------------------------------------------------------

const Creature& Game::shownCreature() const {
    if (screen == Screen::NameEntry || (screen == Screen::Menu && !sessionActive)) return hatchling;
    return creature;
}

HudData Game::currentHud() const {
    HudData h;
    h.coins = wallet.getCoins();
    h.slowLeft = boosts.getSlowRemaining();
    h.luckyLeft = boosts.getLuckyRemaining();
    h.theme = inventory.getTheme();
    h.equipped = inventory.getEquipped();
    if (screen == Screen::Playing && shopOpen) {      // la boutique montre l'objet essayé
        h.theme = shopScreen.previewTheme(inventory);
        h.equipped = shopScreen.previewEquipped(inventory);
    }
    return h;
}

SceneLayout Game::currentLayout() const {
    if (screen == Screen::Menu) return SceneLayout::Menu;
    if (screen == Screen::Playing && shopOpen) return SceneLayout::Shop;
    if (screen == Screen::Playing && demo.isActive()) return SceneLayout::Demo;
    return SceneLayout::Normal;
}

// ---------------------------------------------------------------------------------------------
//  3) Affichage
// ---------------------------------------------------------------------------------------------

void Game::render() {
    window.clear(sf::Color::Black);
    window.setView(view);
    switch (screen) {
        case Screen::Menu:
            ui.drawScene(window);
            menus.draw(window, page, menuContext(), uiTime);
            break;
        case Screen::NameEntry:
            ui.drawNameScreen(window, hatchling, toUtf8(nameBuffer));
            break;
        case Screen::Playing:
            if (shopOpen) {
                ui.drawScene(window);
                shopScreen.draw(window, wallet, inventory, uiTime);
            } else {
                ui.draw(window, creature);
                if (miniGame) miniGame->draw(window);
                if (demo.isActive()) ui.drawDemoPanel(window, demo, clock, evolution, creature);
                menus.draw(window, page, menuContext(), uiTime);
            }
            break;
        case Screen::GameOver:
            ui.draw(window, creature);
            ui.drawGameOverScreen(window, creature);
            break;
    }
    ui.drawMessage(window);   // par-dessus tout le reste
    window.display();
}
