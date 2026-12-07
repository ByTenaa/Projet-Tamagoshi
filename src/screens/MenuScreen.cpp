#include "screens/MenuScreen.hpp"

#include <cmath>
#include <utility>

#include "screens/Context.hpp"
#include "view/Draw.hpp"

namespace {
using draw::Align;
constexpr float MainX = 50.f, MainTop = 186.f, MainW = 330.f;
constexpr float OptionH = 56.f, OptionGap = 14.f;
constexpr float DialogW = 560.f, LineH = 32.f;
const sf::Color DisabledFill(214, 210, 220), DisabledBorder(150, 146, 160), DisabledInk(140, 136, 152);
}  // namespace

MenuScreen::MenuScreen(Context& ctx, Style style, std::string title, std::vector<std::string> lines,
                       std::vector<MenuOption> options, std::size_t selected, std::function<void()> onEscape)
    : Screen(ctx),
      style(style),
      title(std::move(title)),
      lines(std::move(lines)),
      options(std::move(options)),
      selected(selected),
      onEscape(std::move(onEscape)),
      view(ctx.assets) {
    view.setWanderRange(40.f, 150.f, true);   // à droite des options
    if (selected >= this->options.size() || !this->options[selected].enabled) move(1);
}

void MenuScreen::handleEvent(const sf::Event& event) {
    if (event.type == sf::Event::MouseMoved || event.type == sf::Event::MouseButtonPressed) {
        const sf::Vector2f p = event.type == sf::Event::MouseMoved
                                   ? sf::Vector2f(float(event.mouseMove.x), float(event.mouseMove.y))
                                   : sf::Vector2f(float(event.mouseButton.x), float(event.mouseButton.y));
        for (std::size_t i = 0; i < options.size(); ++i) {
            if (!options[i].enabled || !optionRect(i).contains(p)) continue;
            selected = i;
            if (event.type == sf::Event::MouseButtonPressed && event.mouseButton.button == sf::Mouse::Left) activate(i);
        }
        return;
    }
    if (event.type != sf::Event::KeyPressed) return;
    switch (event.key.code) {
        case sf::Keyboard::Up: move(-1); return;
        case sf::Keyboard::Down: move(1); return;
        case sf::Keyboard::Enter:
        case sf::Keyboard::Space: activate(selected); return;
        case sf::Keyboard::Escape:
            if (onEscape) onEscape();
            return;
        default: break;
    }
    for (std::size_t i = 0; i < options.size(); ++i)
        if (options[i].enabled && options[i].shortcut == event.key.code) activate(i);
}

void MenuScreen::update(float realDt) {
    time += realDt;
    if (style != Style::Main) return;
    const GameSession& session = ctx.session;
    view.update(realDt, session.hasPet() ? session.getCreature() : hatchling, false);
}

void MenuScreen::move(int delta) {
    // Passe à l'option suivante (ou précédente) disponible, en boucle
    const int count = static_cast<int>(options.size());
    int index = static_cast<int>(selected);
    for (int step = 0; step < count; ++step) {
        index = ((index + delta) % count + count) % count;
        if (options[static_cast<std::size_t>(index)].enabled) {
            selected = static_cast<std::size_t>(index);
            return;
        }
    }
}

void MenuScreen::activate(std::size_t index) {
    if (index < options.size() && options[index].enabled && options[index].action) options[index].action();
}

sf::FloatRect MenuScreen::dialogRect() const {
    const float height = 96.f + LineH * static_cast<float>(lines.size()) +
                         (OptionH + OptionGap) * static_cast<float>(options.size()) + 16.f;
    return {(960.f - DialogW) / 2.f, (600.f - height) / 2.f, DialogW, height};
}

sf::FloatRect MenuScreen::optionRect(std::size_t index) const {
    const float i = static_cast<float>(index);
    if (style == Style::Main) return {MainX, MainTop + i * (OptionH + OptionGap), MainW, OptionH};
    const sf::FloatRect box = dialogRect();
    const float top = box.top + 92.f + LineH * static_cast<float>(lines.size());
    return {box.left + 70.f, top + i * (OptionH + OptionGap), box.width - 140.f, OptionH};
}

void MenuScreen::draw(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    if (style == Style::Main) {
        draw::background(target, assets, ctx.session.getShop().getDecor());
        view.draw(target);
        const float bob = 3.f * std::sin(time * 2.f);
        draw::outlinedText(target, assets, FontId::Title, title, 48, draw::col::Gold, draw::col::Ink, 4.f, 50.f, 44.f + bob);
        for (std::size_t i = 0; i < lines.size(); ++i)
            draw::outlinedText(target, assets, FontId::Text, lines[i], 38, sf::Color::White, draw::col::Ink, 2.f, 54.f,
                               112.f + 34.f * static_cast<float>(i));
        draw::outlinedText(target, assets, FontId::Text, "Flèches + Entrée, ou la souris   -   F11 : plein écran", 26,
                           sf::Color::White, draw::col::Ink, 2.f, 50.f, 556.f);
        drawOptions(target);
        return;
    }

    draw::dim(target, 150);
    const sf::FloatRect box = dialogRect();
    const bool danger = style == Style::Danger;
    draw::panel(target, box, sf::Color(252, 246, 226, 248), danger ? sf::Color(190, 60, 60) : draw::col::Border, 5.f);
    draw::text(target, assets, FontId::Title, title, 22, danger ? draw::col::Bad : draw::col::Ink,
               box.left + box.width / 2.f, box.top + 30.f, Align::Center);
    for (std::size_t i = 0; i < lines.size(); ++i)
        draw::text(target, assets, FontId::Text, lines[i], 28, draw::col::Muted, box.left + box.width / 2.f,
                   box.top + 70.f + LineH * static_cast<float>(i), Align::Center);
    drawOptions(target);
}

void MenuScreen::drawOptions(sf::RenderTarget& target) {
    Assets& assets = ctx.assets;
    for (std::size_t i = 0; i < options.size(); ++i) {
        const MenuOption& option = options[i];
        sf::FloatRect r = optionRect(i);
        const bool isSelected = i == selected && option.enabled;
        if (isSelected) r.left += 6.f * (0.5f + 0.5f * std::sin(time * 6.f));   // l'option choisie « respire »
        const sf::Color fill = !option.enabled ? DisabledFill : isSelected ? draw::col::Selected : sf::Color(255, 255, 255, 240);
        const sf::Color border = !option.enabled ? DisabledBorder : isSelected ? draw::col::SelectedBorder : draw::col::Border;
        draw::panel(target, r, fill, border, isSelected ? 4.f : 3.f);
        const unsigned size = draw::fitSize(assets, FontId::Title, option.label, 16, 10, r.width - 40.f);
        const float textY = r.top + (r.height - static_cast<float>(size)) / 2.f;
        if (style == Style::Main) {
            draw::text(target, assets, FontId::Title, option.label, size, option.enabled ? draw::col::Ink : DisabledInk,
                       r.left + 24.f, textY);
        } else {
            draw::text(target, assets, FontId::Title, option.label, size, option.enabled ? draw::col::Ink : DisabledInk,
                       r.left + r.width / 2.f, textY, Align::Center);
        }
    }
}
