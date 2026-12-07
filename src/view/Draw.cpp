#include "view/Draw.hpp"

#include <algorithm>
#include <cstdio>

#include "Config.hpp"

namespace draw {

namespace {
// Press Start 2P n'a pas les MAJUSCULES accentuées : « É » s'écrit donc « E » avec elle
sf::String foldCapitalAccents(sf::String s) {
    for (std::size_t i = 0; i < s.getSize(); ++i) {
        const sf::Uint32 c = s[i];
        sf::Uint32 base = 0;
        if (c >= 0xC0 && c <= 0xC5) base = 'A';
        else if (c == 0xC7) base = 'C';
        else if (c >= 0xC8 && c <= 0xCB) base = 'E';
        else if (c >= 0xCC && c <= 0xCF) base = 'I';
        else if (c >= 0xD2 && c <= 0xD6) base = 'O';
        else if (c >= 0xD9 && c <= 0xDC) base = 'U';
        if (base) s[i] = base;
    }
    return s;
}

sf::Text makeText(const Assets& assets, FontId font, const std::string& utf8, unsigned size) {
    sf::String str = sf::String::fromUtf8(utf8.begin(), utf8.end());
    if (font == FontId::Title) str = foldCapitalAccents(str);
    return sf::Text(str, assets.font(font), size);
}

void place(sf::Text& t, float x, float y, Align align) {
    const float width = t.getLocalBounds().width;
    if (align == Align::Center) x -= width / 2.f;
    if (align == Align::Right) x -= width;
    t.setPosition(static_cast<float>(static_cast<int>(x)), static_cast<float>(static_cast<int>(y)));   // net
}
}  // namespace

void text(sf::RenderTarget& target, const Assets& assets, FontId font, const std::string& utf8, unsigned size,
          sf::Color color, float x, float y, Align align) {
    sf::Text t = makeText(assets, font, utf8, size);
    t.setFillColor(color);
    place(t, x, y, align);
    target.draw(t);
}

void outlinedText(sf::RenderTarget& target, const Assets& assets, FontId font, const std::string& utf8,
                  unsigned size, sf::Color fill, sf::Color outline, float thickness, float x, float y,
                  Align align) {
    sf::Text t = makeText(assets, font, utf8, size);
    t.setFillColor(fill);
    t.setOutlineColor(outline);
    t.setOutlineThickness(thickness);
    place(t, x, y, align);
    target.draw(t);
}

float textWidth(const Assets& assets, FontId font, const std::string& utf8, unsigned size) {
    return makeText(assets, font, utf8, size).getLocalBounds().width;
}

std::vector<std::string> wrap(const Assets& assets, FontId font, const std::string& utf8, unsigned size,
                              float maxWidth) {
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&] {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(assets, font, candidate, size) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (char c : utf8) {
        if (c == ' ') flushWord();
        else word += c;
    }
    flushWord();
    if (!line.empty()) lines.push_back(line);
    return lines;
}

void panel(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill, sf::Color border,
           float thickness, bool shadow) {
    sf::RectangleShape r({rect.width, rect.height});
    if (shadow) {
        r.setPosition(rect.left + 4.f, rect.top + 5.f);
        r.setFillColor(col::Shadow);
        target.draw(r);
    }
    r.setPosition(rect.left, rect.top);
    r.setFillColor(border);
    target.draw(r);
    r.setPosition(rect.left + thickness, rect.top + thickness);
    r.setSize({rect.width - 2.f * thickness, rect.height - 2.f * thickness});
    r.setFillColor(fill);
    target.draw(r);
}

void icon(sf::RenderTarget& target, const sf::Texture& texture, float x, float y, float scale, sf::Color tint) {
    sf::Sprite sprite(texture);
    sprite.setPosition(x, y);
    sprite.setScale(scale, scale);
    sprite.setColor(tint);
    target.draw(sprite);
}

void dim(sf::RenderTarget& target, sf::Uint8 alpha) {
    sf::RectangleShape shade({static_cast<float>(cfg::WindowWidth), static_cast<float>(cfg::WindowHeight)});
    shade.setFillColor(sf::Color(10, 5, 30, alpha));
    target.draw(shade);
}

void background(sf::RenderTarget& target, Assets& assets, const std::string& decor) {
    const std::string file = "backgrounds/" + decor + ".png";
    icon(target, assets.texture(assets.exists(file) ? file : "backgrounds/meadow.png"), 0.f, 0.f, cfg::PixelScale);
}

std::string clock(float seconds) {
    const int total = std::max(0, static_cast<int>(seconds));
    char buffer[16];
    std::snprintf(buffer, sizeof(buffer), "%02d:%02d", total / 60, total % 60);
    return buffer;
}

}  // namespace draw

namespace draw {

std::string stageName(EvolutionStage stage) {
    switch (stage) {
        case EvolutionStage::Baby: return "Bébé";
        case EvolutionStage::Teen: return "Ado";
        case EvolutionStage::Adult: break;
    }
    return "Adulte";
}

std::string formName(EvolutionForm form) {
    switch (form) {
        case EvolutionForm::Favorable: return "favorable";
        case EvolutionForm::Unfavorable: return "défavorable";
        case EvolutionForm::Neutral: break;
    }
    return "neutre";
}

std::string stateName(CreatureState state, const Species& kind) {
    switch (state) {
        case CreatureState::Full: return species::agree(kind, "Repu", "Repue");
        case CreatureState::Clean: return "Propre";
        case CreatureState::Happy: return species::agree(kind, "Heureux", "Heureuse");
        case CreatureState::Hungry: return species::agree(kind, "Affamé", "Affamée");
        case CreatureState::Dirty: return "Sale";
        case CreatureState::Sad: return "Triste";
        case CreatureState::Thriving: return "En pleine forme";
        case CreatureState::Sick: return "Malade";
        case CreatureState::Dying: break;
    }
    return species::agree(kind, "Moribond", "Moribonde");
}

unsigned fitSize(const Assets& assets, FontId font, const std::string& utf8, unsigned from, unsigned to,
                 float maxWidth) {
    unsigned size = from;
    while (size > to && textWidth(assets, font, utf8, size) > maxWidth) --size;
    return size;
}

}  // namespace draw
