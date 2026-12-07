#include "screens/ShopScreen.hpp"

#include <algorithm>

#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
constexpr float PanelX = 16.f, PanelY = 16.f, PanelW = 488.f, PanelH = 568.f;
constexpr float RowTop = 80.f, RowH = 48.f, RowGap = 3.f;

std::string needName(NeedKind kind) {
    if (kind == NeedKind::Hunger) return "Faim";
    return kind == NeedKind::Cleanliness ? "Propreté" : "Bonheur";
}

std::string boostIcon(const ShopItem& item) {
    if (item.need == NeedKind::Hunger) return "ui/boost_feast.png";
    return item.need == NeedKind::Cleanliness ? "ui/boost_bath.png" : "ui/boost_party.png";
}
}  // namespace

ShopScreen::ShopScreen(Context& ctx) : Screen(ctx), view(ctx.assets) {
    view.setWanderRange(250.f, 250.f, true);   // à droite de la liste
}

const ShopItem& ShopScreen::selectedItem() const {
    return ctx.session.getShop().getItems()[selected];
}

sf::FloatRect ShopScreen::rowRect(std::size_t index) const {
    return {PanelX + 14.f, RowTop + static_cast<float>(index) * (RowH + RowGap), PanelW - 28.f, RowH};
}

void ShopScreen::handleEvent(const sf::Event& event) {
    const std::size_t count = ctx.session.getShop().getItems().size();
    if (event.type == sf::Event::KeyPressed) {
        switch (event.key.code) {
            case sf::Keyboard::Escape:
            case sf::Keyboard::S: ctx.screens.pop(); break;
            case sf::Keyboard::Up: selected = (selected + count - 1) % count; break;
            case sf::Keyboard::Down: selected = (selected + 1) % count; break;
            case sf::Keyboard::Enter:
            case sf::Keyboard::Space: buySelected(); break;
            default: break;
        }
    } else if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) {
        // 1er clic : on choisit ; 2e clic sur la même ligne : on achète
        const sf::Vector2f p(float(event.mouseButton.x), float(event.mouseButton.y));
        for (std::size_t i = 0; i < count; ++i) {
            if (!rowRect(i).contains(p)) continue;
            if (i == selected) buySelected();
            selected = i;
        }
    }
}

void ShopScreen::buySelected() {
    const ShopItem& item = selectedItem();
    switch (ctx.session.buy(item.id)) {
        case PurchaseResult::Bought:
            say(item.isDecor ? "Nouveau décor : " + item.name + " !" : item.name + " : " + needName(item.need) + " +" +
                                                                           std::to_string(static_cast<int>(item.gain)),
                true);
            ctx.save();
            break;
        case PurchaseResult::DecorApplied:
            say("Décor : " + item.name, true);
            ctx.save();
            break;
        case PurchaseResult::Useless: say("Inutile : sa jauge est déjà presque pleine.", false); break;
        case PurchaseResult::NotEnoughCoins: say("Pas assez de pièces !", false); break;
        case PurchaseResult::Unknown: break;
    }
}

void ShopScreen::say(const std::string& text, bool good) {
    message = text;
    messageGood = good;
    messageTimer = 2.5f;
}

void ShopScreen::update(float realDt) {
    messageTimer = std::max(0.f, messageTimer - realDt);
    const GameSession& session = ctx.session;
    view.update(realDt, session.getCreature(), !session.hasPet());
}

void ShopScreen::draw(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const GameSession& session = ctx.session;
    const ShopItem& item = selectedItem();
    draw::background(target, assets, item.isDecor ? item.id : session.getShop().getDecor());   // aperçu
    view.draw(target);

    draw::panel(target, {PanelX, PanelY, PanelW, PanelH}, sf::Color(252, 246, 226, 244), draw::col::Border, 5.f);
    draw::text(target, assets, FontId::Title, "Boutique", 22, draw::col::Ink, PanelX + 22.f, PanelY + 26.f);
    const std::string coins = std::to_string(session.getCoins());
    const float coinsW = draw::textWidth(assets, FontId::Text, coins, 40);
    draw::icon(target, assets.texture("ui/coin.png"), PanelX + PanelW - 58.f - coinsW, PanelY + 20.f, 2.f);
    draw::text(target, assets, FontId::Text, coins, 40, draw::col::Coin, PanelX + PanelW - 20.f, PanelY + 10.f,
               Align::Right);
    for (std::size_t i = 0; i < session.getShop().getItems().size(); ++i) drawRow(target, i);
    draw::text(target, assets, FontId::Text, "Flèches + Entrée, ou 2 clics : acheter    Échap : fermer", 22,
               draw::col::Muted, PanelX + PanelW / 2.f, PanelY + PanelH - 30.f, Align::Center);

    drawDetails(target);
    if (messageTimer > 0.f) {
        const float alpha = std::min(1.f, messageTimer / 0.5f);
        const float w = std::max(260.f, draw::textWidth(assets, FontId::Text, message, 32) + 40.f);
        const float x = 732.f - w / 2.f;
        draw::panel(target, {x, 22.f, w, 48.f}, sf::Color(34, 28, 70, static_cast<sf::Uint8>(235 * alpha)),
                    messageGood ? sf::Color(120, 220, 120, static_cast<sf::Uint8>(255 * alpha))
                                : sf::Color(255, 120, 120, static_cast<sf::Uint8>(255 * alpha)),
                    3.f, false);
        draw::text(target, assets, FontId::Text, message, 32, sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)),
                   732.f, 28.f, Align::Center);
    }
}

void ShopScreen::drawRow(sf::RenderTarget& target, std::size_t index) {
    Assets& assets = ctx.assets;
    const GameSession& session = ctx.session;
    const Shop& shop = session.getShop();
    const ShopItem& item = shop.getItems()[index];
    const sf::FloatRect r = rowRect(index);
    const bool isSelected = index == selected;
    draw::panel(target, r, isSelected ? draw::col::Selected : sf::Color(255, 255, 255, 235),
                isSelected ? draw::col::SelectedBorder : draw::col::Border, isSelected ? 4.f : 3.f, false);

    if (item.isDecor) {   // vignette du décor
        draw::panel(target, {r.left + 8.f, r.top + 8.f, 52.f, 34.f}, sf::Color::Black, draw::col::Ink, 2.f, false);
        draw::icon(target, assets.texture("backgrounds/" + item.id + ".png"), r.left + 10.f, r.top + 10.f, 0.25f);
    } else {
        draw::icon(target, assets.texture(boostIcon(item)), r.left + 18.f, r.top + 8.f, 2.f);
    }
    const std::string tag =
        item.isDecor ? "Décor" : needName(item.need) + " +" + std::to_string(static_cast<int>(item.gain));
    draw::text(target, assets, FontId::Text, item.name, 30, draw::col::Ink, r.left + 72.f, r.top - 4.f);
    draw::text(target, assets, FontId::Text, tag, 20, draw::col::Muted, r.left + 72.f, r.top + 24.f);

    const float right = r.left + r.width - 14.f;
    if (item.isDecor && shop.owns(item.id)) {
        const bool current = shop.getDecor() == item.id;
        draw::text(target, assets, FontId::Text, current ? "Actif" : "Possédé", 30, draw::col::Good, right, r.top + 4.f,
                   Align::Right);
        return;
    }
    const std::string price = std::to_string(item.price);
    const float priceW = draw::textWidth(assets, FontId::Text, price, 32);
    draw::icon(target, assets.texture("ui/coin.png"), right - priceW - 30.f, r.top + 14.f, 1.5f);
    draw::text(target, assets, FontId::Text, price, 32,
               session.getCoins() >= item.price ? draw::col::Coin : draw::col::Bad, right, r.top + 4.f, Align::Right);
}

void ShopScreen::drawDetails(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    const Shop& shop = ctx.session.getShop();
    const ShopItem& item = selectedItem();
    const sf::FloatRect card{520.f, 476.f, 424.f, 108.f};
    draw::panel(target, card, sf::Color(252, 246, 226, 244), draw::col::Border, 4.f);
    const float cx = card.left + card.width / 2.f;
    draw::text(target, assets, FontId::Title, item.name, 14, draw::col::Ink, cx, card.top + 14.f, Align::Center);

    std::string description, action;
    if (!item.isDecor) {
        description = needName(item.need) + " +" + std::to_string(static_cast<int>(item.gain)) + " tout de suite.";
        action = "Entrée : acheter (" + std::to_string(item.price) + " pièces)";
    } else if (!shop.owns(item.id)) {
        description = "Un nouveau décor, gardé pour toujours.";
        action = "Entrée : acheter (" + std::to_string(item.price) + " pièces)";
    } else {
        description = "Tu as déjà ce décor.";
        action = shop.getDecor() == item.id ? "C'est le décor actuel" : "Entrée : mettre ce décor";
    }
    draw::text(target, assets, FontId::Text, description, 26, draw::col::Muted, cx, card.top + 36.f, Align::Center);
    draw::text(target, assets, FontId::Text, action, 28, draw::col::Ink, cx, card.top + 66.f, Align::Center);
}
