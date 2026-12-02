#include "ui/Menu.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include "ui/DrawUtils.hpp"

namespace {
using draw::Align;
using Font = Resources::FontId;
}  // namespace

void MenuList::setEntries(std::vector<MenuEntry> newEntries) {
    entries = std::move(newEntries);
    if (selected < 0 || selected >= static_cast<int>(entries.size())) selected = 0;
    move(0);
}

// L'indice est simplement mémorisé : setEntries() le ramène sur un bouton existant et actif si besoin.
void MenuList::setSelected(int index) { selected = std::max(0, index); }

sf::FloatRect MenuList::rectOf(int index) const {
    if (horizontal) return {area.left + static_cast<float>(index) * (itemWidth + gap), area.top, itemWidth, itemHeight};
    return {area.left, area.top + static_cast<float>(index) * (itemHeight + gap), area.width, itemHeight};
}

int MenuList::indexAt(const sf::Vector2f& p) const {
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        if (rectOf(i).contains(p)) return i;
    }
    return -1;
}

// Se déplace vers l'entrée suivante / précédente en sautant les entrées grisées.
// step = 0 : ne bouge pas, mais vérifie que l'entrée choisie est active (sinon prend la première active).
void MenuList::move(int step) {
    const int n = static_cast<int>(entries.size());
    if (n == 0) return;
    int i = selected;
    for (int tries = 0; tries < n; ++tries) {
        if (step != 0 || tries > 0) i = ((i + (step == 0 ? 1 : step)) % n + n) % n;
        if (entries[static_cast<std::size_t>(i)].enabled) {
            selected = i;
            return;
        }
    }
}

int MenuList::handleEvent(const sf::Event& event) {
    switch (event.type) {
        case sf::Event::MouseMoved: {
            const int i = indexAt({static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y)});
            if (i >= 0 && entries[static_cast<std::size_t>(i)].enabled) selected = i;
            break;
        }
        case sf::Event::MouseButtonPressed:
            if (event.mouseButton.button == sf::Mouse::Left) {
                const int i = indexAt({static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y)});
                if (i >= 0 && entries[static_cast<std::size_t>(i)].enabled) {
                    selected = i;
                    return i;
                }
            }
            break;
        case sf::Event::KeyPressed:
            if (event.key.code == (horizontal ? sf::Keyboard::Left : sf::Keyboard::Up)) move(-1);
            else if (event.key.code == (horizontal ? sf::Keyboard::Right : sf::Keyboard::Down)) move(+1);
            else if ((event.key.code == sf::Keyboard::Enter || event.key.code == sf::Keyboard::Space) && !entries.empty() &&
                     entries[static_cast<std::size_t>(selected)].enabled)
                return selected;
            else {
                for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
                    const auto& e = entries[static_cast<std::size_t>(i)];
                    if (e.enabled && e.hotkey != sf::Keyboard::Unknown && e.hotkey == event.key.code) {
                        selected = i;
                        return i;
                    }
                }
            }
            break;
        default: break;
    }
    return -1;
}

void MenuList::draw(sf::RenderTarget& target, float time) const {
    for (int i = 0; i < static_cast<int>(entries.size()); ++i) {
        const MenuEntry& e = entries[static_cast<std::size_t>(i)];
        sf::FloatRect r = rectOf(i);
        const bool sel = i == selected && e.enabled;
        if (sel) {
            r.left += 6.f * (0.5f + 0.5f * std::sin(time * 6.f));    // le bouton choisi "respire"
        }
        sf::Color fill = sel ? sf::Color(255, 238, 170) : draw::col::Cream;
        sf::Color border = sel ? sf::Color(214, 150, 20) : draw::col::Border;
        sf::Color ink = draw::col::Ink;
        if (!e.enabled) {
            fill = sf::Color(214, 210, 220);
            border = sf::Color(150, 146, 160);
            ink = sf::Color(140, 136, 152);
        }
        draw::panel(target, r, fill, border, 4.f);

        float textX = r.left + 18.f;
        if (!e.icon.empty()) {
            const sf::Texture& tex = Resources::texture(e.icon);
            const float scale = tex.getSize().x >= 24 ? 2.f : 3.f;
            draw::icon(target, tex, r.left + 12.f, r.top + (r.height - static_cast<float>(tex.getSize().y) * scale) / 2.f, scale,
                       e.enabled ? sf::Color::White : sf::Color(255, 255, 255, 110));
            textX = r.left + 12.f + static_cast<float>(tex.getSize().x) * scale + 14.f;
        }
        const bool hasDetail = !e.detail.empty();
        draw::text(target, e.label, Font::Pixel, 16, ink, textX, hasDetail ? r.top + 8.f : r.top + (r.height - 16.f) / 2.f - 1.f);
        if (hasDetail)
            draw::text(target, e.detail, Font::Text, 24, e.enabled ? sf::Color(110, 100, 150) : ink, textX, r.top + r.height - 30.f);
        if (!e.badge.empty())
            draw::text(target, e.badge, Font::Text, 28, e.enabled ? sf::Color(176, 112, 0) : ink,
                       r.left + r.width - 14.f, r.top + 2.f, Align::Right);
        if (!e.hotkeyLabel.empty())
            draw::text(target, "[" + e.hotkeyLabel + "]", Font::Text, 28, e.enabled ? sf::Color(150, 140, 180) : ink,
                       textX + draw::textWidth(e.label, Font::Pixel, 16) + 16.f, r.top + 0.f);
    }
}
