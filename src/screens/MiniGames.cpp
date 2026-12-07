#include "screens/MiniGames.hpp"

#include "screens/MemoryScreen.hpp"
#include "screens/RpsScreen.hpp"

namespace {
template <typename ScreenType>
std::unique_ptr<Screen> open(Context& ctx) {
    return std::make_unique<ScreenType>(ctx);
}
}  // namespace

const std::vector<MiniGameEntry>& miniGames() {
    // Un nouveau mini-jeu : sa règle dans model/ (une classe MiniGame), son écran dans screens/
    // (une classe MiniGameScreen), puis une ligne ici. Voir docs/AJOUTER.md.
    static const std::vector<MiniGameEntry> list = {
        {"Chifoumi", 'C', open<RpsScreen>},
        {"Memory", 'M', open<MemoryScreen>},
    };
    return list;
}
