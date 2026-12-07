// Species : retrouve une espèce de créature (le catalogue est dans Config.hpp) et accorde les phrases à son genre.
#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#include "Config.hpp"

using Species = cfg::Species;

namespace species {

std::size_t count();
const Species& at(std::size_t index);       // hors limites : la première (celle par défaut)
const Species& byId(std::string_view id);   // inconnue (sauvegarde ancienne ou abîmée) : la première
std::size_t indexOf(const Species& kind);

// Accords en français : agree(kind, "né", "née") donne « née » pour la patate
inline const char* agree(const Species& kind, const char* masculine, const char* feminine) {
    return kind.feminine ? feminine : masculine;
}
inline const char* pronoun(const Species& kind) {   // « il » ou « elle »
    return agree(kind, "il", "elle");
}
std::string capitalized(std::string text);   // « patate » -> « Patate », « écureuil » -> « Écureuil »

}  // namespace species
