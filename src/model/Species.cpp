#include "model/Species.hpp"

#include <iterator>

namespace species {

std::size_t count() {
    return std::size(cfg::AllSpecies);
}

const Species& at(std::size_t index) {
    return index < count() ? cfg::AllSpecies[index] : cfg::AllSpecies[0];
}

const Species& byId(std::string_view id) {
    for (const Species& kind : cfg::AllSpecies)
        if (id == kind.id) return kind;
    return cfg::AllSpecies[0];
}

std::size_t indexOf(const Species& kind) {
    for (std::size_t i = 0; i < count(); ++i)
        if (&cfg::AllSpecies[i] == &kind) return i;
    return 0;
}

std::string capitalized(std::string text) {
    if (text.empty()) return text;
    const auto first = static_cast<unsigned char>(text[0]);
    if (first >= 'a' && first <= 'z') {
        text[0] = static_cast<char>(first - 'a' + 'A');
    } else if (first == 0xC3 && text.size() > 1) {
        // Lettres accentuées en UTF-8 (à, é, î...) : 0xC3 puis 0xA0-0xBE ; la majuscule est 0x20 plus bas
        const auto second = static_cast<unsigned char>(text[1]);
        if (second >= 0xA0 && second <= 0xBE && second != 0xB7) text[1] = static_cast<char>(second - 0x20);
    }
    return text;
}

}  // namespace species
