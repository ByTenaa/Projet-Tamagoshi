#include "ui/MenuScreens.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "Config.hpp"
#include "actions/ActionController.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

constexpr float W = static_cast<float>(cfg::WindowWidth);
constexpr float H = static_cast<float>(cfg::WindowHeight);
constexpr int RulesPageCount = 4;

const sf::Color Muted(110, 100, 150);

std::string formatTime(float seconds) {
    const int total = std::max(0, static_cast<int>(seconds));
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d:%02d", total / 60, total % 60);
    return buf;
}

std::string yesNo(bool value) { return value ? "OUI" : "NON"; }

void dim(sf::RenderTarget& target, sf::Uint8 alpha) {
    sf::RectangleShape r({W, H});
    r.setFillColor(sf::Color(10, 5, 30, alpha));
    target.draw(r);
}

// Titre avec contour sombre : lisible sur n'importe quel décor.
void outlinedText(sf::RenderTarget& target, const std::string& s, Font font, unsigned size, sf::Color fill, sf::Color outline,
                  float x, float y, Align align, float thickness) {
    for (float dx : {-thickness, 0.f, thickness}) {
        for (float dy : {-thickness, 0.f, thickness}) {
            if (dx != 0.f || dy != 0.f) draw::text(target, s, font, size, outline, x + dx, y + dy, align);
        }
    }
    draw::text(target, s, font, size, fill, x, y, align);
}

// Garde la fin d'un long chemin : « ...u/Cesichi ».
std::string fitEnd(const std::string& text, Font font, unsigned size, float maxWidth) {
    if (draw::textWidth(text, font, size) <= maxWidth) return text;
    std::string cut = text;
    while (cut.size() > 4 && draw::textWidth("..." + cut, font, size) > maxWidth) cut.erase(0, 1);
    return "..." + cut;
}

std::string num(float v) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%d", static_cast<int>(std::lround(v)));
    return buf;
}

struct RulesText {
    std::string title;
    std::vector<std::string> paragraphs;     // un paragraphe qui commence par "- " est une puce
};

const RulesText& rulesTextFor(int index) {
    static const std::vector<RulesText> pages = {
        {"1. Prendre soin de ta patate",
         {"- Ta patate a trois jauges : Faim, Propreté et Bonheur. Elles baissent toutes seules avec le temps.",
          "- Nourrir (N) remplit la faim (un repas coûte " + std::to_string(cfg::FeedCost) + " pièces), Nettoyer (L) remplit la propreté et Jouer (J) remplit le bonheur.",
          "- Jauge à 80 ou plus : elle est repue, propre ou heureuse. Jauge à 20 ou moins : elle est affamée, sale ou triste.",
          "- Deux jauges à 20 ou moins : elle est malade. Les trois : elle est moribonde. Les trois à zéro : elle meurt.",
          "- Attention : quand elle a faim, elle devient agressive ! (voir la page 4)"}},
        {"2. Grandir et évoluer",
         {"- Elle passe par trois stades : Bébé, puis Ado après 2 minutes de jeu, puis Adulte après 5 minutes.",
          "- À chaque évolution, le jeu calcule son score : la moyenne des trois jauges à cet instant précis.",
          "- Score de " + num(cfg::FavorableScore) + " ou plus : forme favorable. Moins de " + num(cfg::UnfavorableScore) +
              " : forme défavorable. Entre les deux : forme neutre.",
          "- Chaque évolution te rapporte des pièces : " + std::to_string(cfg::EvolutionCoinsFavorable) + " (favorable), " +
              std::to_string(cfg::EvolutionCoinsNeutral) + " (neutre) ou " + std::to_string(cfg::EvolutionCoinsUnfavorable) +
              " (défavorable).",
          "- Après la deuxième évolution, elle garde sa forme finale."}},
        {"3. Pièces, mini-jeux et boutique",
         {"- Tu commences avec " + std::to_string(cfg::StartingCoins) + " pièces. Tu en gagnes en jouant et à chaque évolution.",
          "- Le bouton Jouer te laisse choisir un mini-jeu : chifoumi, attrape-pommes, memory ou écho. Victoire : " +
              std::to_string(cfg::CoinsWin) + " pièces, égalité : " + std::to_string(cfg::CoinsDraw) + ", défaite : " +
              std::to_string(cfg::CoinsLose) + " (multipliées selon le jeu).",
          "- Le bonheur gagné dépend du résultat : +" + num(cfg::PlayHappinessWin) + " pour une victoire, +" +
              num(cfg::PlayHappinessDraw) + " pour une égalité, +" + num(cfg::PlayHappinessLose) + " pour une défaite.",
          "- La boutique (S) vend des accessoires (tête, visage, cou), des boosts utilisés tout de suite et des thèmes de décor. "
          "Tu peux essayer un objet avant de l'acheter.",
          "- Le jeu est en pause dans les menus et dans la boutique."}},
        {"4. Faim, agressivité et commandes",
         {"- Une patate affamée (faim à 20 ou moins) est furieuse : elle fume, grogne et bondit. Si tu cliques sur elle à ce moment-là, "
          "elle te mord et le bonheur baisse de " + num(cfg::BitePenalty) + ". Donne-lui vite à manger ! (Si elle est aussi malade, "
          "elle est trop faible pour s'énerver.)",
          "- Clic sur la patate : câlin quand tout va bien. Touches : N, L, J, S (boutique), Échap (menu ou retour), "
          "F1 ou Tab (mode démo), F11 (plein écran).",
          "- Dans un mini-jeu, Échap abandonne la partie : pas de gain, pas de perte."}}};
    return pages[static_cast<std::size_t>(std::clamp(index, 0, RulesPageCount - 1))];
}

}  // namespace

// ---------------------------------------------------------------------------------------------
//  Construction et sélection des listes
// ---------------------------------------------------------------------------------------------

MenuScreens::MenuScreens()
    : mainList({50.f, 178.f, 330.f, 0.f}, 50.f, 10.f),
      saveList({230.f, 308.f, 500.f, 0.f}, 46.f, 10.f),
      rulesList({160.f, 504.f, 640.f, 0.f}, 48.f, 20.f),
      settingsList({210.f, 128.f, 540.f, 0.f}, 62.f, 10.f),
      confirmList({285.f, 336.f, 390.f, 0.f}, 50.f, 30.f),
      pauseList({280.f, 118.f, 400.f, 0.f}, 48.f, 8.f),
      gameList({130.f, 128.f, 700.f, 0.f}, 66.f, 10.f) {
    rulesList.setHorizontal(200.f);
    confirmList.setHorizontal(180.f);
}

MenuList& MenuScreens::listFor(MenuPage page) {
    switch (page) {
        case MenuPage::Main: return mainList;
        case MenuPage::Save: return saveList;
        case MenuPage::Rules: return rulesList;
        case MenuPage::Settings: return settingsList;
        case MenuPage::Pause: return pauseList;
        case MenuPage::GameSelect: return gameList;
        case MenuPage::ConfirmNew:
        case MenuPage::ConfirmDelete:
        case MenuPage::ConfirmQuit:
        case MenuPage::None: break;
    }
    return confirmList;
}

void MenuScreens::enter(MenuPage page, bool keepSelection) {
    if (page == MenuPage::None) return;
    rulesPage = 0;
    if (keepSelection) return;
    MenuList& list = listFor(page);
    const bool confirm = page == MenuPage::ConfirmNew || page == MenuPage::ConfirmDelete || page == MenuPage::ConfirmQuit;
    list.setSelected(confirm ? 1 : 0);     // pour une question, « Non » est choisi d'office
}

void MenuScreens::rebuild(MenuPage page, const MenuContext& ctx) {
    auto entry = [](const std::string& label, bool enabled = true, const std::string& detail = "") {
        MenuEntry e;
        e.label = label;
        e.enabled = enabled;
        e.detail = detail;
        return e;
    };

    switch (page) {
        case MenuPage::Main:
            mainList.setEntries({entry("Continuer", ctx.sessionActive || ctx.save.exists), entry("Nouvelle partie"),
                                 entry("Sauvegarde"), entry("Règles"), entry("Paramètres"), entry("Quitter")});
            break;
        case MenuPage::Save:
            saveList.setEntries({entry("Charger la partie", ctx.save.exists), entry("Sauvegarder maintenant", ctx.sessionActive),
                                 entry("Supprimer la sauvegarde", ctx.save.exists), entry("Retour")});
            break;
        case MenuPage::Rules:
            rulesList.setEntries({entry("Précédent", rulesPage > 0), entry("Suivant", rulesPage < RulesPageCount - 1),
                                  entry("Retour")});
            break;
        case MenuPage::Settings:
            settingsList.setEntries(
                {entry("Plein écran : " + yesNo(ctx.settings.fullscreen), true, "Aussi avec la touche F11, à tout moment"),
                 entry("Synchro verticale : " + yesNo(ctx.settings.vsync), true, "Évite les images déchirées"),
                 entry("Sauvegarde auto : " + yesNo(ctx.settings.autosave), true, "Toutes les 20 s et aux moments importants"),
                 entry("Retour")});
            break;
        case MenuPage::Pause:
            pauseList.setEntries({entry("Reprendre"), entry("Sauvegarder la partie"), entry("Règles"), entry("Paramètres"),
                                  entry("Retour au menu"), entry("Quitter le jeu")});
            break;
        case MenuPage::ConfirmNew:
        case MenuPage::ConfirmDelete:
        case MenuPage::ConfirmQuit:
            confirmList.setEntries({entry("Oui"), entry("Non")});
            break;
        case MenuPage::GameSelect: {
            std::vector<MenuEntry> entries;
            const char* letters[] = {"C", "A", "M", "E"};
            const sf::Keyboard::Key keys[] = {sf::Keyboard::C, sf::Keyboard::A, sf::Keyboard::M, sf::Keyboard::E};
            for (int i = 0; i < MiniGameKindCount; ++i) {
                const MiniGameKind kind = static_cast<MiniGameKind>(i);
                MenuEntry e = entry(toString(kind), true, description(kind));
                e.icon = iconFile(kind);
                e.hotkey = keys[i];
                e.hotkeyLabel = letters[i];
                const int win = ActionController::reward(kind, MiniGameResult::Win) * ctx.coinMultiplier;
                e.badge = "victoire : +" + std::to_string(win);
                entries.push_back(e);
            }
            entries.push_back(entry("Retour"));
            gameList.setEntries(entries);
            break;
        }
        case MenuPage::None: break;
    }
}

// ---------------------------------------------------------------------------------------------
//  Événements
// ---------------------------------------------------------------------------------------------

MenuChoice MenuScreens::handleEvent(MenuPage page, const sf::Event& event, const MenuContext& ctx) {
    if (page == MenuPage::None) return MenuChoice::None;
    rebuild(page, ctx);

    if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Escape) {
            switch (page) {
                case MenuPage::Main: return MenuChoice::None;
                case MenuPage::Pause: return MenuChoice::Resume;
                case MenuPage::ConfirmNew:
                case MenuPage::ConfirmDelete:
                case MenuPage::ConfirmQuit: return MenuChoice::No;
                default: return MenuChoice::Back;
            }
        }
        if (page == MenuPage::Rules && (event.key.code == sf::Keyboard::Left || event.key.code == sf::Keyboard::Right)) {
            rulesPage = std::clamp(rulesPage + (event.key.code == sf::Keyboard::Right ? 1 : -1), 0, RulesPageCount - 1);
            return MenuChoice::None;
        }
    }

    const int i = listFor(page).handleEvent(event);
    if (i < 0) return MenuChoice::None;

    switch (page) {
        case MenuPage::Main: {
            static const MenuChoice map[] = {MenuChoice::Continue, MenuChoice::NewGame, MenuChoice::OpenSave,
                                             MenuChoice::OpenRules, MenuChoice::OpenSettings, MenuChoice::Quit};
            return map[i];
        }
        case MenuPage::Save: {
            static const MenuChoice map[] = {MenuChoice::LoadSave, MenuChoice::SaveNow, MenuChoice::DeleteSave, MenuChoice::Back};
            return map[i];
        }
        case MenuPage::Rules:
            if (i == 0) rulesPage = std::max(0, rulesPage - 1);
            else if (i == 1) rulesPage = std::min(RulesPageCount - 1, rulesPage + 1);
            else return MenuChoice::Back;
            return MenuChoice::None;
        case MenuPage::Settings: {
            static const MenuChoice map[] = {MenuChoice::ToggleFullscreen, MenuChoice::ToggleVsync, MenuChoice::ToggleAutosave,
                                             MenuChoice::Back};
            return map[i];
        }
        case MenuPage::Pause: {
            static const MenuChoice map[] = {MenuChoice::Resume,   MenuChoice::SaveNow, MenuChoice::OpenRules,
                                             MenuChoice::OpenSettings, MenuChoice::ToMenu, MenuChoice::Quit};
            return map[i];
        }
        case MenuPage::ConfirmNew:
        case MenuPage::ConfirmDelete:
        case MenuPage::ConfirmQuit: return i == 0 ? MenuChoice::Yes : MenuChoice::No;
        case MenuPage::GameSelect:
            if (i < MiniGameKindCount) {
                chosenGame = static_cast<MiniGameKind>(i);
                return MenuChoice::PlayGame;
            }
            return MenuChoice::Back;
        case MenuPage::None: break;
    }
    return MenuChoice::None;
}

// ---------------------------------------------------------------------------------------------
//  Dessin
// ---------------------------------------------------------------------------------------------

void MenuScreens::draw(sf::RenderTarget& target, MenuPage page, const MenuContext& ctx, float time) {
    if (page == MenuPage::None) return;
    rebuild(page, ctx);
    switch (page) {
        case MenuPage::Main: drawMain(target, ctx, time); break;
        case MenuPage::Save: drawSave(target, ctx, time); break;
        case MenuPage::Rules: drawRules(target, time); break;
        case MenuPage::Settings: drawSettings(target, ctx, time); break;
        case MenuPage::Pause: drawPause(target, ctx, time); break;
        case MenuPage::GameSelect: drawGameSelect(target, time); break;
        case MenuPage::ConfirmNew:
        case MenuPage::ConfirmDelete:
        case MenuPage::ConfirmQuit: drawConfirm(target, page, time); break;
        case MenuPage::None: break;
    }
}

void MenuScreens::drawMain(sf::RenderTarget& target, const MenuContext& ctx, float time) {
    const float bob = 3.f * std::sin(time * 2.f);
    outlinedText(target, "CESICHI", Font::Pixel, 48, draw::col::Gold, draw::col::Ink, 50.f, 44.f + bob, Align::Left, 4.f);
    outlinedText(target, "ton animal virtuel", Font::Text, 38, sf::Color::White, draw::col::Ink, 54.f, 112.f, Align::Left, 2.f);
    mainList.draw(target, time);

    outlinedText(target, "Flèches + Entrée, ou la souris   -   F11 : plein écran", Font::Text, 26, sf::Color::White, draw::col::Ink,
                 50.f, H - 36.f, Align::Left, 2.f);
    if (ctx.saveFailed)
        outlinedText(target, "Attention : la sauvegarde n'a pas pu être écrite sur le disque !", Font::Text, 28, sf::Color(255, 150, 150),
                     draw::col::Ink, 50.f, H - 66.f, Align::Left, 2.f);
}

void MenuScreens::drawSave(sf::RenderTarget& target, const MenuContext& ctx, float time) {
    dim(target, 150);
    draw::panel(target, {150.f, 30.f, 660.f, 540.f}, sf::Color(235, 228, 250, 246), draw::col::Border, 5.f);
    draw::text(target, "Sauvegarde", Font::Pixel, 26, draw::col::Ink, 480.f, 52.f, Align::Center);

    draw::panel(target, {180.f, 104.f, 600.f, 186.f}, sf::Color(255, 255, 255, 235), draw::col::Border, 3.f, false);
    if (ctx.save.exists) {
        draw::text(target, ctx.save.name, Font::Pixel, 20, draw::col::Ink, 480.f, 120.f, Align::Center);
        draw::text(target, ctx.save.stageLine, Font::Text, 32, draw::col::Ink, 480.f, 152.f, Align::Center);
        draw::text(target, "Âge " + formatTime(ctx.save.age) + "    Pièces : " + std::to_string(ctx.save.coins) +
                               "    Achats : " + std::to_string(ctx.save.itemCount),
                   Font::Text, 30, Muted, 480.f, 188.f, Align::Center);
    } else {
        draw::text(target, "Aucune partie sauvegardée", Font::Text, 36, Muted, 480.f, 150.f, Align::Center);
    }
    draw::text(target, "Dossier : " + fitEnd(ctx.saveDirectory, Font::Text, 22, 560.f), Font::Text, 22, sf::Color(130, 120, 160),
               480.f, 252.f, Align::Center);
    if (ctx.saveFailed)
        draw::text(target, "Échec de l'écriture sur le disque !", Font::Text, 28, draw::col::Bad, 480.f, 224.f, Align::Center);
    saveList.draw(target, time);
}

void MenuScreens::drawRules(sf::RenderTarget& target, float time) {
    dim(target, 150);
    draw::panel(target, {50.f, 24.f, 860.f, 552.f}, sf::Color(252, 246, 226, 248), draw::col::Border, 5.f);
    draw::text(target, "Règles du jeu", Font::Pixel, 24, draw::col::Ink, 480.f, 42.f, Align::Center);

    const RulesText& page = rulesTextFor(rulesPage);
    draw::text(target, page.title, Font::Pixel, 15, sf::Color(150, 70, 170), 480.f, 90.f, Align::Center);

    float y = 126.f;
    constexpr float x = 84.f;
    constexpr float textW = 790.f;
    for (const std::string& paragraph : page.paragraphs) {
        const bool bullet = paragraph.rfind("- ", 0) == 0;
        const std::string body = bullet ? paragraph.substr(2) : paragraph;
        const float indent = bullet ? 26.f : 0.f;
        if (bullet) draw::text(target, "-", Font::Text, 28, sf::Color(214, 150, 20), x, y);
        for (const std::string& line : draw::wrapText(body, Font::Text, 28, textW - indent)) {
            draw::text(target, line, Font::Text, 28, draw::col::Ink, x + indent, y);
            y += 27.f;
        }
        y += 7.f;
    }

    char buf[32];
    std::snprintf(buf, sizeof(buf), "Page %d / %d", rulesPage + 1, RulesPageCount);
    draw::text(target, buf, Font::Text, 28, Muted, 480.f, 466.f, Align::Center);
    rulesList.draw(target, time);
}

void MenuScreens::drawSettings(sf::RenderTarget& target, const MenuContext& ctx, float time) {
    dim(target, 150);
    draw::panel(target, {180.f, 40.f, 600.f, 520.f}, sf::Color(235, 228, 250, 246), draw::col::Border, 5.f);
    draw::text(target, "Paramètres", Font::Pixel, 26, draw::col::Ink, 480.f, 66.f, Align::Center);
    settingsList.draw(target, time);
    draw::text(target, "Les réglages sont enregistrés tout de suite.", Font::Text, 26, Muted, 480.f, 450.f, Align::Center);
    draw::text(target, "Dossier : " + fitEnd(ctx.saveDirectory, Font::Text, 22, 540.f), Font::Text, 22, sf::Color(130, 120, 160), 480.f,
               484.f, Align::Center);
}

void MenuScreens::drawConfirm(sf::RenderTarget& target, MenuPage page, float time) {
    dim(target, 170);
    draw::panel(target, {170.f, 140.f, 620.f, 270.f}, sf::Color(252, 246, 226, 250), sf::Color(214, 120, 40), 5.f);
    std::string title, line1, line2;
    switch (page) {
        case MenuPage::ConfirmNew:
            title = "Nouvelle partie ?";
            line1 = "Ta patate, tes pièces et tes achats";
            line2 = "de la partie sauvegardée seront effacés.";
            break;
        case MenuPage::ConfirmDelete:
            title = "Supprimer ?";
            line1 = "La sauvegarde sera effacée pour de bon.";
            line2 = "(Tes paramètres sont conservés.)";
            break;
        default:
            title = "Quitter ?";
            line1 = "La sauvegarde auto est désactivée :";
            line2 = "ta progression récente sera perdue.";
            break;
    }
    draw::text(target, title, Font::Pixel, 22, draw::col::Ink, 480.f, 166.f, Align::Center);
    draw::text(target, line1, Font::Text, 34, draw::col::Ink, 480.f, 222.f, Align::Center);
    draw::text(target, line2, Font::Text, 30, Muted, 480.f, 262.f, Align::Center);
    confirmList.draw(target, time);
}

void MenuScreens::drawPause(sf::RenderTarget& target, const MenuContext& ctx, float time) {
    dim(target, 150);
    draw::panel(target, {250.f, 36.f, 460.f, 500.f}, sf::Color(235, 228, 250, 246), draw::col::Border, 5.f);
    draw::text(target, "Pause", Font::Pixel, 28, draw::col::Ink, 480.f, 62.f, Align::Center);
    pauseList.draw(target, time);
    draw::text(target, ctx.settings.autosave ? "Sauvegarde auto : activée" : "Sauvegarde auto : désactivée", Font::Text, 26, Muted,
               480.f, 500.f, Align::Center);
}

void MenuScreens::drawGameSelect(sf::RenderTarget& target, float time) {
    dim(target, 150);
    draw::panel(target, {100.f, 36.f, 760.f, 520.f}, sf::Color(235, 228, 250, 246), draw::col::Border, 5.f);
    draw::text(target, "Choisis un jeu", Font::Pixel, 24, draw::col::Ink, 480.f, 60.f, Align::Center);
    draw::text(target, "Clique sur un jeu, ou tape la lettre entre crochets.", Font::Text, 28, Muted, 480.f, 94.f, Align::Center);
    gameList.draw(target, time);
}
