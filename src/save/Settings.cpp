#include "save/Settings.hpp"

#include <sstream>

#include "save/TextFormat.hpp"

std::string Settings::toText() const {
    std::ostringstream out;
    out << "fullscreen=" << (fullscreen ? 1 : 0) << "\n"
        << "vsync=" << (vsync ? 1 : 0) << "\n"
        << "autosave=" << (autosave ? 1 : 0) << "\n";
    return out.str();
}

Settings Settings::fromText(const std::string& text) {
    Settings s;
    const auto kv = textformat::parse(text);
    s.fullscreen = textformat::getBool(kv, "fullscreen", s.fullscreen);
    s.vsync = textformat::getBool(kv, "vsync", s.vsync);
    s.autosave = textformat::getBool(kv, "autosave", s.autosave);
    return s;
}
