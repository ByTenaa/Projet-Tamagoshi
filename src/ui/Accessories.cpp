#include "ui/Accessories.hpp"

#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <tuple>

#include "ui/Resources.hpp"

namespace {

using AnchorKey = std::tuple<std::string, std::string, std::size_t>;

const std::map<AnchorKey, FrameAnchor>& anchorTable() {
    static const std::map<AnchorKey, FrameAnchor> table = [] {
        std::map<AnchorKey, FrameAnchor> t;
        std::ifstream in(Resources::path("creature/anchors.txt"));
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ls(line);
            std::string key, anim;
            std::size_t frame = 0;
            FrameAnchor a{};
            if (ls >> key >> anim >> frame >> a.cx >> a.top >> a.eye >> a.eyeDx >> a.neck >> a.rx)
                t[{key, anim, frame}] = a;
        }
        return t;
    }();
    return table;
}

struct Pivot {
    float x = 0.f;
    float y = 0.f;
};

const std::map<std::string, Pivot>& pivotTable() {
    static const std::map<std::string, Pivot> table = [] {
        std::map<std::string, Pivot> t;
        std::ifstream in(Resources::path("accessories/pivots.txt"));
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == '#') continue;
            std::istringstream ls(line);
            std::string id, stage;
            int w = 0, h = 0;
            Pivot p;
            if (ls >> id >> stage >> w >> h >> p.x >> p.y) t[id + "_" + stage] = p;
        }
        return t;
    }();
    return table;
}

const char* stageName(EvolutionStage s) {
    switch (s) {
        case EvolutionStage::Baby: return "baby";
        case EvolutionStage::Teen: return "teen";
        default: return "adult";
    }
}

void drawOne(sf::RenderTarget& target, const std::string& id, const char* stage, float anchorX, float anchorY,
             sf::Vector2f frameTopLeft, float scale, sf::Color tint) {
    if (id.empty()) return;
    const std::string name = id + "_" + stage;
    const auto& pivots = pivotTable();
    const auto it = pivots.find(name);
    if (it == pivots.end()) return;
    sf::Sprite sprite(Resources::texture("accessories/" + name + ".png"));
    // On place sur la grille des pixels logiques : sinon l'objet "tremble" d'un demi-pixel.
    const float px = std::round(anchorX - it->second.x);
    const float py = std::round(anchorY - it->second.y);
    sprite.setPosition(frameTopLeft.x + px * scale, frameTopLeft.y + py * scale);
    sprite.setScale(scale, scale);
    sprite.setColor(tint);
    target.draw(sprite);
}

}  // namespace

namespace accessories {

const FrameAnchor* anchorFor(const std::string& spriteKey, const std::string& animation, std::size_t frame) {
    const auto& t = anchorTable();
    const auto it = t.find({spriteKey, animation, frame});
    return it == t.end() ? nullptr : &it->second;
}

void draw(sf::RenderTarget& target, const Equipped& worn, EvolutionStage stage, const FrameAnchor& a,
          sf::Vector2f frameTopLeft, float scale, sf::Color tint) {
    const char* st = stageName(stage);
    // Du plus bas au plus haut : le cou d'abord, la tête en dernier (le chapeau passe devant les cornes).
    drawOne(target, worn.neck, st, a.cx, a.neck, frameTopLeft, scale, tint);
    drawOne(target, worn.face, st, a.cx, a.eye, frameTopLeft, scale, tint);
    drawOne(target, worn.head, st, a.cx, a.top, frameTopLeft, scale, tint);
}

}  // namespace accessories
