#include "screens/NameScreen.hpp"

#include <cmath>
#include <memory>

#include "screens/Context.hpp"
#include "screens/PlayScreen.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
// Le choix de l'espèce, en bas de l'écran (seulement s'il y a plusieurs espèces)
const sf::FloatRect PickerBox(190.f, 478.f, 580.f, 96.f);
const sf::FloatRect PreviousArrow(206.f, 494.f, 44.f, 44.f);
const sf::FloatRect NextArrow(710.f, 494.f, 44.f, 44.f);
constexpr float PickerTextWidth = 430.f;   // place entre les deux flèches
}  // namespace

NameScreen::NameScreen(Context& ctx, bool fullReset)
    : Screen(ctx),
      fullReset(fullReset),
      speciesIndex(species::indexOf(ctx.session.getCreature().getSpecies())),   // la même que la dernière
      hatchling(cfg::DefaultName, species::at(speciesIndex)),
      view(ctx.assets) {
    view.setWanderRange(-200.f, 200.f);
}

bool NameScreen::isAllowed(sf::Uint32 c) {
    // Lettres (accents compris), chiffres, espace, tiret et apostrophe
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == ' ' || c == '-' ||
           c == '\'' || (c >= 0xC0 && c <= 0xFF && c != 0xD7 && c != 0xF7) || c == 0x152 || c == 0x153;
}

const Species& NameScreen::chosen() const {
    return species::at(speciesIndex);
}

void NameScreen::changeSpecies(int delta) {
    const int count = static_cast<int>(species::count());
    if (count < 2) return;
    speciesIndex = static_cast<std::size_t>(((static_cast<int>(speciesIndex) + delta) % count + count) % count);
    hatchling = Creature(cfg::DefaultName, chosen());
}

void NameScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::TextEntered) {
        const sf::Uint32 c = event.text.unicode;
        if (c == '\b' && !name.isEmpty()) name.erase(name.getSize() - 1);
        else if (isAllowed(c) && name.getSize() < cfg::MaxNameLength && !(c == ' ' && name.isEmpty())) name += c;
    } else if (event.type == sf::Event::KeyPressed) {
        if (event.key.code == sf::Keyboard::Enter) start();
        if (event.key.code == sf::Keyboard::Escape) ctx.screens.pop();
        if (event.key.code == sf::Keyboard::Left) changeSpecies(-1);
        if (event.key.code == sf::Keyboard::Right) changeSpecies(1);
    } else if (event.type == sf::Event::MouseButtonPressed && species::count() > 1) {
        const sf::Vector2f p(float(event.mouseButton.x), float(event.mouseButton.y));
        if (PreviousArrow.contains(p)) changeSpecies(-1);
        if (NextArrow.contains(p)) changeSpecies(1);
    }
}

void NameScreen::start() {
    std::string utf8;
    for (sf::Uint8 byte : name.toUtf8()) utf8 += static_cast<char>(byte);
    while (!utf8.empty() && utf8.back() == ' ') utf8.pop_back();

    GameSession& session = ctx.session;
    if (fullReset) session.newGame(utf8, chosen());
    else session.adoptNewPet(utf8, chosen());
    ctx.save();
    const Species& kind = chosen();
    ctx.notify(session.getCreature().getName() + species::agree(kind, " est né !", " est née !") +
               species::agree(kind, " Prends bien soin de lui.", " Prends bien soin d'elle."));
    ctx.screens.replaceAll(std::make_unique<PlayScreen>(ctx));
}

void NameScreen::update(float realDt) {
    time += realDt;
    view.update(realDt, hatchling, false);
}

void NameScreen::draw(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const Species& kind = chosen();
    draw::background(target, assets, ctx.session.getShop().getDecor());
    view.draw(target);

    draw::panel(target, {170.f, 24.f, 620.f, 262.f}, sf::Color(252, 246, 226, 245), draw::col::Border, 5.f);
    draw::text(target, assets, FontId::Title, "CESICHI", 40, draw::col::Ink, 480.f, 44.f, Align::Center);
    draw::text(target, assets, FontId::Text,
               std::string(species::agree(kind, "Ton nouveau ", "Ta nouvelle ")) + kind.name + " vient de naître !", 30,
               draw::col::Muted, 480.f, 96.f, Align::Center);
    draw::text(target, assets, FontId::Text, std::string("Comment va-t-") + species::pronoun(kind) + " s'appeler ?", 34,
               draw::col::Ink, 480.f, 128.f, Align::Center);

    draw::panel(target, {260.f, 176.f, 440.f, 52.f}, sf::Color::White, draw::col::Ink, 4.f, false);
    std::string shown;
    for (sf::Uint8 byte : name.toUtf8()) shown += static_cast<char>(byte);
    if (std::fmod(time, 1.f) < 0.6f) shown += "_";   // curseur qui clignote
    draw::text(target, assets, FontId::Title, shown, 20, draw::col::Ink, 280.f, 192.f);
    draw::text(target, assets, FontId::Text,
               "Entrée : valider (vide = " + std::string(cfg::DefaultName) + ")     Échap : retour", 26, draw::col::Muted,
               480.f, 238.f, Align::Center);

    if (species::count() > 1) drawSpeciesPicker(target);
}

void NameScreen::drawSpeciesPicker(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const Species& kind = chosen();
    draw::panel(target, PickerBox, sf::Color(252, 246, 226, 245), draw::col::Border, 4.f);
    for (const auto& [box, arrow] : {std::pair{PreviousArrow, "<"}, std::pair{NextArrow, ">"}}) {
        draw::panel(target, box, draw::col::Selected, draw::col::SelectedBorder, 3.f, false);
        draw::text(target, assets, FontId::Title, arrow, 18, draw::col::Ink, box.left + box.width / 2.f, box.top + 13.f,
                   Align::Center);
    }
    draw::text(target, assets, FontId::Title, species::capitalized(kind.name), 18, draw::col::Ink, 480.f, 494.f,
               Align::Center);
    const unsigned size = draw::fitSize(assets, FontId::Text, kind.description, 24, 16, PickerTextWidth);
    draw::text(target, assets, FontId::Text, kind.description, size, draw::col::Muted, 480.f, 518.f, Align::Center);
    draw::text(target, assets, FontId::Text, "Gauche / Droite : changer d'espèce", 22, draw::col::Muted, 480.f, 544.f,
               Align::Center);
}
