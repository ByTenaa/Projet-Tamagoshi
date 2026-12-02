#include "save/SaveData.hpp"

#include <algorithm>
#include <iomanip>
#include <sstream>

#include "Config.hpp"
#include "save/TextFormat.hpp"

namespace {

float clampNeed(float v) { return std::clamp(v, 0.f, cfg::NeedMax); }

// Un nom lisible : pas de caractère de contrôle, pas trop long, pas vide.
std::string cleanName(const std::string& raw) {
    std::string out;
    for (unsigned char c : raw) {
        if (c >= 32 && c != 127) out += static_cast<char>(c);
    }
    out = textformat::trim(out);
    if (out.size() > cfg::MaxNameLength * 2) out.resize(cfg::MaxNameLength * 2);   // UTF-8 : jusqu'à 2 octets / lettre
    return out.empty() ? std::string(cfg::DefaultName) : out;
}

}  // namespace

std::string SaveData::toText() const {
    std::ostringstream o;
    o << std::fixed << std::setprecision(2);
    o << "# Sauvegarde de Cesichi (ne pas modifier à la main)\n";
    o << "version=" << FormatVersion << "\n";
    o << "coins=" << coins << "\n";
    o << "owned=" << textformat::join(owned) << "\n";
    o << "equipHead=" << equipped.head << "\n";
    o << "equipFace=" << equipped.face << "\n";
    o << "equipNeck=" << equipped.neck << "\n";
    o << "theme=" << theme << "\n";
    o << "hasCreature=" << (hasCreature ? 1 : 0) << "\n";
    if (hasCreature) {
        o << "name=" << name << "\n";
        o << "hunger=" << hunger << "\n";
        o << "cleanliness=" << cleanliness << "\n";
        o << "happiness=" << happiness << "\n";
        o << "age=" << age << "\n";
        o << "gameTime=" << gameTime << "\n";
        o << "stage=" << stage << "\n";
        o << "form=" << form << "\n";
        o << "nextDeadline=" << nextDeadline << "\n";
        o << "slowLeft=" << slowLeft << "\n";
        o << "luckyLeft=" << luckyLeft << "\n";
    }
    return o.str();
}

bool SaveData::fromText(const std::string& text, SaveData& out) {
    const auto kv = textformat::parse(text);
    if (textformat::getInt(kv, "version", 0) != FormatVersion) return false;

    SaveData d;
    d.coins = std::max(0, textformat::getInt(kv, "coins", cfg::StartingCoins));
    for (const auto& id : textformat::split(textformat::getString(kv, "owned"))) d.owned.insert(id);
    d.equipped.head = textformat::getString(kv, "equipHead");
    d.equipped.face = textformat::getString(kv, "equipFace");
    d.equipped.neck = textformat::getString(kv, "equipNeck");
    d.theme = textformat::getString(kv, "theme", "meadow");

    d.hasCreature = textformat::getBool(kv, "hasCreature", false);
    if (d.hasCreature) {
        d.name = cleanName(textformat::getString(kv, "name"));
        d.hunger = clampNeed(textformat::getFloat(kv, "hunger", cfg::InitialNeed));
        d.cleanliness = clampNeed(textformat::getFloat(kv, "cleanliness", cfg::InitialNeed));
        d.happiness = clampNeed(textformat::getFloat(kv, "happiness", cfg::InitialNeed));
        d.age = std::max(0.f, textformat::getFloat(kv, "age", 0.f));
        d.gameTime = std::max(0.f, textformat::getFloat(kv, "gameTime", 0.f));
        d.stage = std::clamp(textformat::getInt(kv, "stage", 0), 0, 2);
        d.form = std::clamp(textformat::getInt(kv, "form", 0), 0, 2);
        d.nextDeadline = std::max(0, textformat::getInt(kv, "nextDeadline", 0));
        d.slowLeft = std::max(0.f, textformat::getFloat(kv, "slowLeft", 0.f));
        d.luckyLeft = std::max(0.f, textformat::getFloat(kv, "luckyLeft", 0.f));
    }
    out = d;
    return true;
}
