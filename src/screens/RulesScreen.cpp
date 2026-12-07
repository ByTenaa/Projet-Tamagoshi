#include "screens/RulesScreen.hpp"

#include <algorithm>

#include "Config.hpp"
#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;

std::string n(float value) {   // 30.f -> « 30 »
    return std::to_string(static_cast<int>(value));
}

std::string minutes(float seconds) {   // 120.f -> « 2 min »
    return std::to_string(static_cast<int>(seconds) / 60) + " min";
}
}  // namespace

RulesScreen::RulesScreen(Context& ctx) : Screen(ctx), pages(makePages(ctx.session.getCreature().getSpecies())) {}

std::vector<RulesScreen::Page> RulesScreen::makePages(const Species& kind) {
    // Les phrases sont accordées à l'espèce : « elle est affamée » ou « il est affamé »
    const auto g = [&kind](const char* masculine, const char* feminine) {
        return std::string(species::agree(kind, masculine, feminine));
    };
    const std::string it = species::pronoun(kind);
    const std::string It = species::capitalized(it);
    return {
        {"Ses besoins",
         {It + " a 3 jauges, de 0 à 100 : Faim, Propreté et Bonheur. Elles baissent toutes seules avec le temps.",
          "- " + n(cfg::AlmostFullThreshold) + " ou plus : " + g("Repu", "Repue") + ", Propre, " +
              g("Heureux", "Heureuse") + ". Les 3 à la fois : En pleine forme.",
          "- " + n(cfg::AlmostEmptyThreshold) + " ou moins : " + g("Affamé", "Affamée") + ", Sale, Triste.",
          "- 2 jauges presque vides : Malade. Les 3 : " + g("Moribond", "Moribonde") + ".",
          "- Les 3 jauges à 0 : " + it + " meurt. Tes pièces et tes décors sont gardés pour la suite.",
          "- " + g("Affamé", "Affamée") + " (mais pas encore malade), " + it + " devient " + g("agressif", "agressive") +
              " : " + it + " grogne, bondit et mord."}},
        {g("Prendre soin de lui", "Prendre soin d'elle"),
         {"- Nourrir [N] : coûte " + std::to_string(cfg::FeedCost) + " pièces. Faim +" + n(cfg::FeedHungerGain) +
              ", Bonheur +" + n(cfg::FeedHappinessGain) + ".",
          "- Nettoyer [L] : Propreté +" + n(cfg::CleanCleanlinessGain) + ".",
          "- Jouer [J] : un mini-jeu. Bonheur +" + n(cfg::PlayHappinessWin) + " si tu gagnes, +" +
              n(cfg::PlayHappinessDraw) + " en cas d'égalité, +" + n(cfg::PlayHappinessLose) +
              " si tu perds. Mais jouer donne faim (-" + n(cfg::PlayHungerCost) + ") et salit (-" +
              n(cfg::PlayCleanlinessCost) + ").",
          "- Clic sur " + g("lui", "elle") + " : un câlin. " + g("Agressif", "Agressive") + ", " + it +
              " mord : Bonheur -" + n(cfg::BitePenalty) + ".",
          "- Boutique [S] et Menu [Échap] mettent le jeu en pause."}},
        {"Grandir",
         {It + " naît bébé, devient ado à " + minutes(cfg::EvolutionDeadlines[0]) + " puis adulte à " +
              minutes(cfg::EvolutionDeadlines[1]) + " de jeu.",
          "Sa forme dépend de la moyenne de ses 3 jauges au moment d'évoluer :",
          "- " + n(cfg::FavorableScore) + " ou plus : forme favorable, +" + std::to_string(cfg::EvolutionCoinsFavorable) +
              " pièces.",
          "- moins de " + n(cfg::UnfavorableScore) + " : forme défavorable, +" +
              std::to_string(cfg::EvolutionCoinsUnfavorable) + " pièces.",
          "- entre les deux : forme neutre, +" + std::to_string(cfg::EvolutionCoinsNeutral) + " pièces.",
          "Le temps s'arrête dans les menus et la boutique, mais pas pendant un mini-jeu."}},
        {"Pièces, mini-jeux et démo",
         {"Tu commences avec " + std::to_string(cfg::StartingCoins) + " pièces. Un mini-jeu rapporte " +
              std::to_string(cfg::CoinsWin) + " / " + std::to_string(cfg::CoinsDraw) + " / " +
              std::to_string(cfg::CoinsLose) + " pièces (victoire / égalité / défaite), une fois et demie plus au Memory.",
          "- Chifoumi : " + std::to_string(cfg::RpsRounds) + " manches. P pierre, F feuille, C ciseaux.",
          "- Memory : " + std::to_string(cfg::MemoryColumns * cfg::MemoryRows / 2) + " paires. " +
              std::to_string(cfg::MemoryWinMoves) + " coups ou moins pour gagner.",
          "- Boutique : boosts (+" + n(cfg::BoostGain) + " sur une jauge) et décors, achetés une fois pour toujours.",
          "- Mode démo [F1] ou [Tab] : accélérer le temps, régler les jauges... pour tout montrer vite.",
          "La partie est sauvegardée toute seule. F11 : plein écran."}}};
}

void RulesScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
            case sf::Keyboard::Left: turn(-1); break;
            case sf::Keyboard::Right: turn(1); break;
            case sf::Keyboard::Escape:
            case sf::Keyboard::Enter: ctx.screens.pop(); break;
            default: break;
        }
    } else if (event.type == sf::Event::MouseButtonPressed) {
        // Clic à gauche : page précédente ; à droite : page suivante (après la dernière, on ferme)
        if (event.mouseButton.x < 480) turn(-1);
        else if (page + 1 < static_cast<int>(pages.size())) turn(1);
        else ctx.screens.pop();
    }
}

void RulesScreen::turn(int delta) {
    page = std::clamp(page + delta, 0, static_cast<int>(pages.size()) - 1);
}

void RulesScreen::draw(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    draw::dim(target, 150);
    draw::panel(target, {50.f, 24.f, 860.f, 552.f}, sf::Color(252, 246, 226, 248), draw::col::Border, 5.f);
    draw::text(target, assets, FontId::Title, "Règles du jeu", 24, draw::col::Ink, 480.f, 44.f, Align::Center);
    const Page& current = pages[static_cast<std::size_t>(page)];
    draw::text(target, assets, FontId::Title, current.title, 15, sf::Color(150, 70, 170), 480.f, 90.f, Align::Center);

    constexpr float x = 84.f;
    constexpr float width = 790.f;
    float y = 124.f;
    for (const std::string& paragraph : current.paragraphs) {
        const bool bullet = paragraph.rfind("- ", 0) == 0;
        const std::string body = bullet ? paragraph.substr(2) : paragraph;
        const float indent = bullet ? 26.f : 0.f;
        if (bullet) draw::text(target, assets, FontId::Text, "-", 28, draw::col::SelectedBorder, x, y);
        for (const std::string& line : draw::wrap(assets, FontId::Text, body, 28, width - indent)) {
            draw::text(target, assets, FontId::Text, line, 28, draw::col::Ink, x + indent, y);
            y += 27.f;
        }
        y += 10.f;
    }
    draw::text(target, assets, FontId::Text,
               "Page " + std::to_string(page + 1) + " / " + std::to_string(pages.size()) +
                   "      Flèches ou clic : changer de page      Échap : fermer",
               24, draw::col::Muted, 480.f, 532.f, Align::Center);
}
