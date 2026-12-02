#include "ui/ShopScreen.hpp"

#include <algorithm>
#include <cmath>

#include "Config.hpp"
#include "ui/DrawUtils.hpp"

namespace {

using draw::Align;
using Font = Resources::FontId;

constexpr float W = static_cast<float>(cfg::WindowWidth);

constexpr float PanelX = 16.f, PanelY = 16.f, PanelW = 520.f, PanelH = 568.f;
constexpr float TabY = 70.f, TabW = 156.f, TabH = 40.f, TabGap = 8.f;
constexpr float RowTop = 122.f, RowH = 48.f, RowGap = 6.f;

const sf::Color Muted(110, 100, 150);

std::string iconPath(const ShopItem& item) {
    switch (item.category) {
        case ItemCategory::Accessory: return "accessories/" + item.id + "_adult.png";
        case ItemCategory::Boost: return "ui/boost_" + item.id + ".png";
        case ItemCategory::Theme: return "backgrounds/" + item.id + ".png";
    }
    return "";
}

std::string tagOf(const ShopItem& item) {
    switch (item.category) {
        case ItemCategory::Accessory: return "Accessoire (" + toString(item.slot) + ")";
        case ItemCategory::Boost: return "Boost, utilisé tout de suite";
        case ItemCategory::Theme: return "Décor";
    }
    return "";
}

// Dessine l'icône d'un objet centrée dans la case (cx, cy) de 52 x 40 pixels.
void drawItemIcon(sf::RenderTarget& target, const ShopItem& item, float cx, float cy) {
    const std::string file = iconPath(item);
    const sf::Texture& tex = Resources::texture(file);
    const float w = static_cast<float>(tex.getSize().x), h = static_cast<float>(tex.getSize().y);
    float scale;
    if (item.category == ItemCategory::Theme) scale = 0.25f;                  // vignette du décor : 48 x 30
    else if (item.category == ItemCategory::Boost) scale = 2.f;               // 32 x 32
    else scale = std::max(1.f, std::floor(std::min(46.f / w, 38.f / h)));     // accessoire : le plus grand qui tient
    sf::Sprite sprite(tex);
    sprite.setScale(scale, scale);
    sprite.setPosition(std::round(cx - w * scale / 2.f), std::round(cy - h * scale / 2.f));
    target.draw(sprite);
    if (item.category == ItemCategory::Theme) {
        sf::RectangleShape frame({w * scale, h * scale});
        frame.setPosition(sprite.getPosition());
        frame.setFillColor(sf::Color::Transparent);
        frame.setOutlineThickness(2.f);
        frame.setOutlineColor(draw::col::Ink);
        target.draw(frame);
    }
}

void drawCoins(sf::RenderTarget& target, int amount, float rightX, float y, unsigned size, sf::Color color, float iconScale) {
    const std::string s = std::to_string(amount);
    const float tw = draw::textWidth(s, Font::Text, size);
    draw::text(target, s, Font::Text, size, color, rightX, y, Align::Right);
    draw::icon(target, Resources::texture("ui/coin.png"), rightX - tw - 6.f - 16.f * iconScale, y + (static_cast<float>(size) * 0.62f - 8.f * iconScale), iconScale);
}

}  // namespace

// ---------------------------------------------------------------------------------------------
//  Géométrie
// ---------------------------------------------------------------------------------------------

sf::FloatRect ShopScreen::tabRect(int index) const {
    return {PanelX + 20.f + static_cast<float>(index) * (TabW + TabGap), TabY, TabW, TabH};
}

sf::FloatRect ShopScreen::rowRect(int visibleIndex) const {
    return {PanelX + 14.f, RowTop + static_cast<float>(visibleIndex) * (RowH + RowGap), PanelW - 28.f, RowH};
}

sf::FloatRect ShopScreen::buttonRect() const { return {552.f, 536.f, 392.f, 48.f}; }

int ShopScreen::rowAt(sf::Vector2f p) const {
    const int n = static_cast<int>(items().size());
    for (int v = 0; v < VisibleRows; ++v) {
        if (scroll[tab] + v < n && rowRect(v).contains(p)) return scroll[tab] + v;
    }
    return -1;
}

std::vector<const ShopItem*> ShopScreen::items() const {
    static const ItemCategory byTab[TabCount] = {ItemCategory::Accessory, ItemCategory::Boost, ItemCategory::Theme};
    return Catalog::byCategory(byTab[tab]);
}

const ShopItem* ShopScreen::getSelected() const {
    const auto list = items();
    if (selected[tab] < 0 || selected[tab] >= static_cast<int>(list.size())) return nullptr;
    return list[static_cast<std::size_t>(selected[tab])];
}

// ---------------------------------------------------------------------------------------------
//  Logique de l'écran
// ---------------------------------------------------------------------------------------------

void ShopScreen::open() {
    tab = 0;
    for (int i = 0; i < TabCount; ++i) selected[i] = scroll[i] = 0;
    statusTimer = 0.f;
}

void ShopScreen::select(int index) {
    const int n = static_cast<int>(items().size());
    if (n == 0) return;
    selected[tab] = std::clamp(index, 0, n - 1);
    if (selected[tab] < scroll[tab]) scroll[tab] = selected[tab];
    if (selected[tab] >= scroll[tab] + VisibleRows) scroll[tab] = selected[tab] - VisibleRows + 1;
}

void ShopScreen::switchTab(int step) { tab = (tab + step + TabCount) % TabCount; }

void ShopScreen::update(float dt) {
    if (statusTimer > 0.f) statusTimer -= dt;
}

void ShopScreen::setStatus(const std::string& utf8, bool good) {
    status = utf8;
    statusGood = good;
    statusTimer = 3.f;
}

ShopScreen::Command ShopScreen::handleEvent(const sf::Event& event) {
    switch (event.type) {
        case sf::Event::MouseMoved:
            mouse = {static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y)};
            break;
        case sf::Event::MouseWheelScrolled:
            select(selected[tab] - (event.mouseWheelScroll.delta > 0 ? 1 : -1));
            break;
        case sf::Event::MouseButtonPressed: {
            if (event.mouseButton.button != sf::Mouse::Left) break;
            const sf::Vector2f p(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
            for (int i = 0; i < TabCount; ++i) {
                if (tabRect(i).contains(p)) tab = i;
            }
            const int row = rowAt(p);
            if (row >= 0) select(row);
            if (buttonRect().contains(p) && getSelected()) return Command::Activate;
            break;
        }
        case sf::Event::KeyPressed:
            switch (event.key.code) {
                case sf::Keyboard::Escape:
                case sf::Keyboard::S: return Command::Close;
                case sf::Keyboard::Up: select(selected[tab] - 1); break;
                case sf::Keyboard::Down: select(selected[tab] + 1); break;
                case sf::Keyboard::Left: switchTab(-1); break;
                case sf::Keyboard::Right: switchTab(+1); break;
                case sf::Keyboard::Enter:
                case sf::Keyboard::Space:
                    if (getSelected()) return Command::Activate;
                    break;
                default: break;
            }
            break;
        default: break;
    }
    return Command::None;
}

std::string ShopScreen::previewTheme(const Inventory& inventory) const {
    const ShopItem* item = getSelected();
    if (item && item->category == ItemCategory::Theme) return item->id;
    return inventory.getTheme();
}

Equipped ShopScreen::previewEquipped(const Inventory& inventory) const {
    Equipped worn = inventory.getEquipped();
    const ShopItem* item = getSelected();
    if (item && item->category == ItemCategory::Accessory) worn.set(item->slot, item->id);
    return worn;
}

// ---------------------------------------------------------------------------------------------
//  Dessin
// ---------------------------------------------------------------------------------------------

void ShopScreen::draw(sf::RenderTarget& target, const Wallet& wallet, const Inventory& inventory, float time) const {
    // --- panneau de gauche : titre, pièces, onglets, liste ---
    draw::panel(target, {PanelX, PanelY, PanelW, PanelH}, sf::Color(252, 246, 226, 244), draw::col::Border, 5.f);
    draw::text(target, "Boutique", Font::Pixel, 22, draw::col::Ink, PanelX + 22.f, PanelY + 22.f);
    drawCoins(target, wallet.getCoins(), PanelX + PanelW - 22.f, PanelY + 6.f, 40, sf::Color(176, 112, 0), 2.f);

    static const char* tabNames[TabCount] = {"Accessoires", "Boosts", "Décors"};
    for (int i = 0; i < TabCount; ++i) {
        sf::FloatRect r = tabRect(i);
        const bool active = i == tab;
        const bool hover = r.contains(mouse);
        if (!active) r.top += 4.f, r.height -= 4.f;
        draw::panel(target, r, active ? sf::Color(255, 238, 170) : (hover ? sf::Color(240, 232, 250) : sf::Color(214, 206, 232)),
                    active ? sf::Color(214, 150, 20) : draw::col::Border, 3.f, false);
        draw::text(target, tabNames[i], Font::Text, 30, active ? draw::col::Ink : Muted, r.left + r.width / 2.f, r.top - 2.f,
                   Align::Center);
    }

    draw::text(target, "Flèches : choisir    Entrée : valider    Échap : fermer", Font::Text, 22, Muted, PanelX + PanelW / 2.f,
               PanelY + PanelH - 38.f, Align::Center);

    const auto list = items();
    for (int v = 0; v < VisibleRows; ++v) {
        const int index = scroll[tab] + v;
        if (index >= static_cast<int>(list.size())) break;
        const ShopItem& item = *list[static_cast<std::size_t>(index)];
        const sf::FloatRect r = rowRect(v);
        const bool sel = index == selected[tab];
        const bool hover = r.contains(mouse);
        draw::panel(target, r, sel ? sf::Color(255, 238, 170) : (hover ? sf::Color(250, 244, 222) : sf::Color(255, 255, 255, 235)),
                    sel ? sf::Color(214, 150, 20) : draw::col::Border, sel ? 4.f : 3.f, false);
        drawItemIcon(target, item, r.left + 36.f, r.top + r.height / 2.f);
        draw::text(target, item.name, Font::Text, 30, draw::col::Ink, r.left + 72.f, r.top - 9.f);
        draw::text(target, tagOf(item), Font::Text, 22, Muted, r.left + 72.f, r.top + 19.f);

        // à droite : ce qu'on en fait (déjà acheté) ou son prix
        const float right = r.left + r.width - 14.f;
        if (inventory.owns(item.id) && item.category != ItemCategory::Boost) {
            std::string tag = "Possédé";
            sf::Color color(40, 130, 70);
            if (item.category == ItemCategory::Accessory && inventory.isEquipped(item.id)) tag = "Porté";
            if (item.category == ItemCategory::Theme && inventory.getTheme() == item.id) tag = "Actif";
            draw::text(target, tag, Font::Text, 30, color, right, r.top + 1.f, Align::Right);
        } else {
            const bool affordable = wallet.canAfford(item.price);
            drawCoins(target, item.price, right, r.top - 1.f, 34, affordable ? sf::Color(176, 112, 0) : draw::col::Bad, 1.5f);
        }
    }
    const int total = static_cast<int>(list.size());
    if (scroll[tab] > 0) draw::text(target, "^", Font::Text, 28, Muted, PanelX + PanelW / 2.f, RowTop - 22.f, Align::Center);
    if (scroll[tab] + VisibleRows < total)
        draw::text(target, "v", Font::Text, 28, Muted, PanelX + PanelW - 26.f, PanelY + PanelH - 36.f, Align::Center);

    // --- à droite : message, fiche de l'objet et bouton principal ---
    if (statusTimer > 0.f && !status.empty()) {
        const float alpha = std::min(1.f, statusTimer / 0.5f);
        const float w = std::max(260.f, draw::textWidth(status, Font::Text, 34) + 40.f);
        const float x = 740.f - w / 2.f;
        draw::panel(target, {x, 22.f, w, 48.f}, sf::Color(34, 28, 70, static_cast<sf::Uint8>(235 * alpha)),
                    statusGood ? sf::Color(120, 220, 120, static_cast<sf::Uint8>(255 * alpha))
                               : sf::Color(255, 120, 120, static_cast<sf::Uint8>(255 * alpha)),
                    3.f, false);
        draw::text(target, status, Font::Text, 34, sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)), 740.f, 29.f,
                   Align::Center);
    }

    const ShopItem* item = getSelected();
    if (!item) return;
    draw::panel(target, {552.f, 452.f, 392.f, 78.f}, sf::Color(252, 246, 226, 244), draw::col::Border, 4.f);
    draw::text(target, item->name, Font::Pixel, 13, draw::col::Ink, 748.f, 460.f, Align::Center);
    float y = 475.f;
    int lines = 0;
    for (const std::string& line : draw::wrapText(item->description, Font::Text, 24, 368.f)) {
        if (++lines > 2) break;
        draw::text(target, line, Font::Text, 24, Muted, 748.f, y, Align::Center);
        y += 22.f;
    }

    // bouton principal
    std::string label;
    bool enabled = true, showPrice = false;
    const bool owned = inventory.owns(item->id);
    switch (item->category) {
        case ItemCategory::Accessory:
            if (owned) label = inventory.isEquipped(item->id) ? "Enlever" : "Porter";
            else label = "Acheter", showPrice = true;
            break;
        case ItemCategory::Boost: label = "Acheter et utiliser", showPrice = true; break;
        case ItemCategory::Theme:
            if (owned) {
                const bool current = inventory.getTheme() == item->id;
                label = current ? "Décor actuel" : "Appliquer";
                enabled = !current;
            } else {
                label = "Acheter", showPrice = true;
            }
            break;
    }
    sf::FloatRect b = buttonRect();
    const bool hoverBtn = b.contains(mouse) && enabled;
    if (hoverBtn) b.top -= 3.f;
    const sf::Color fill = !enabled ? sf::Color(190, 186, 200)
                                    : (showPrice && !wallet.canAfford(item->price) ? sf::Color(225, 160, 150)
                                                                                     : (hoverBtn ? sf::Color(150, 235, 140) : sf::Color(110, 210, 110)));
    draw::panel(target, b, fill, draw::col::Ink, 4.f);
    const float tw = draw::textWidth(label, Font::Text, 34);
    const float priceW = showPrice ? draw::textWidth(std::to_string(item->price), Font::Text, 34) + 16.f * 2.f + 12.f : 0.f;
    const float startX = b.left + b.width / 2.f - (tw + priceW) / 2.f;
    draw::text(target, label, Font::Text, 34, enabled ? draw::col::Ink : sf::Color(110, 106, 120), startX, b.top - 2.f);
    if (showPrice) {
        draw::icon(target, Resources::texture("ui/coin.png"), startX + tw + 14.f, b.top + 8.f, 2.f);
        draw::text(target, std::to_string(item->price), Font::Text, 34, draw::col::Ink, startX + tw + 14.f + 38.f, b.top - 2.f);
    }
    (void)time;
    (void)W;
}
