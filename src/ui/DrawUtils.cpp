#include "ui/DrawUtils.hpp"

namespace draw {

// La police pixel (Press Start 2P) n'a pas les MAJUSCULES accentuées : « É » s'afficherait en « é ».
// Pour elle, on écrit donc « E » (les minuscules accentuées, elles, existent).
static sf::String foldCapitalAccents(sf::String s) {
    for (std::size_t i = 0; i < s.getSize(); ++i) {
        const sf::Uint32 c = s[i];
        char base = 0;
        if (c >= 0xC0 && c <= 0xC5) base = 'A';
        else if (c == 0xC7) base = 'C';
        else if (c >= 0xC8 && c <= 0xCB) base = 'E';
        else if (c >= 0xCC && c <= 0xCF) base = 'I';
        else if (c >= 0xD2 && c <= 0xD6) base = 'O';
        else if (c >= 0xD9 && c <= 0xDC) base = 'U';
        if (base) s[i] = static_cast<sf::Uint32>(base);
    }
    return s;
}

static sf::Text makeText(const std::string& utf8, Resources::FontId font, unsigned size, sf::Color color) {
    sf::Text t;
    t.setFont(Resources::font(font));
    sf::String str = sf::String::fromUtf8(utf8.begin(), utf8.end());
    if (font == Resources::FontId::Pixel) str = foldCapitalAccents(str);
    t.setString(str);
    t.setCharacterSize(size);
    t.setFillColor(color);
    return t;
}

float textWidth(const std::string& utf8, Resources::FontId font, unsigned size) {
    return makeText(utf8, font, size, sf::Color::White).getLocalBounds().width;
}

void text(sf::RenderTarget& target, const std::string& utf8, Resources::FontId font, unsigned size,
          sf::Color color, float x, float y, Align align) {
    sf::Text t = makeText(utf8, font, size, color);
    const float w = t.getLocalBounds().width;
    if (align == Align::Center) x -= w / 2.f;
    if (align == Align::Right) x -= w;
    t.setPosition(static_cast<float>(static_cast<int>(x)), static_cast<float>(static_cast<int>(y)));
    target.draw(t);
}

void panel(sf::RenderTarget& target, const sf::FloatRect& rect, sf::Color fill, sf::Color border,
           float thickness, bool shadow) {
    sf::RectangleShape r;
    if (shadow) {
        r.setPosition(rect.left + 4.f, rect.top + 5.f);
        r.setSize({rect.width, rect.height});
        r.setFillColor(col::Shadow);
        target.draw(r);
    }
    r.setPosition(rect.left, rect.top);
    r.setSize({rect.width, rect.height});
    r.setFillColor(border);
    target.draw(r);
    r.setPosition(rect.left + thickness, rect.top + thickness);
    r.setSize({rect.width - 2 * thickness, rect.height - 2 * thickness});
    r.setFillColor(fill);
    target.draw(r);
}

void icon(sf::RenderTarget& target, const sf::Texture& texture, float x, float y, float scale, sf::Color tint) {
    sf::Sprite s(texture);
    s.setPosition(x, y);
    s.setScale(scale, scale);
    s.setColor(tint);
    target.draw(s);
}

std::vector<std::string> wrapText(const std::string& utf8, Resources::FontId font, unsigned size, float maxWidth) {
    std::vector<std::string> lines;
    std::string line, word;
    auto flushWord = [&]() {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && textWidth(candidate, font, size) > maxWidth) {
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

}  // namespace draw
