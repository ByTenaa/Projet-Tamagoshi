#include "actions/ActionController.hpp"

#include <cmath>

#include "Config.hpp"
#include "actions/CatchGame.hpp"
#include "actions/EchoGame.hpp"
#include "actions/MemoryGame.hpp"
#include "actions/RockPaperScissors.hpp"

void ActionController::feed(Creature& creature) { creature.feed(); }

void ActionController::clean(Creature& creature) { creature.clean(); }

std::unique_ptr<MiniGame> ActionController::startPlay() { return startPlay(MiniGameKind::RockPaperScissors); }

std::unique_ptr<MiniGame> ActionController::startPlay(MiniGameKind kind) {
    switch (kind) {
        case MiniGameKind::Catch: return std::make_unique<CatchGame>();
        case MiniGameKind::Memory: return std::make_unique<MemoryGame>();
        case MiniGameKind::Echo: return std::make_unique<EchoGame>();
        case MiniGameKind::RockPaperScissors: break;
    }
    return std::make_unique<RockPaperScissors>();
}

void ActionController::endPlay(Creature& creature, MiniGameResult result) { creature.play(result); }

int ActionController::reward(MiniGameKind kind, MiniGameResult result) {
    int base = cfg::CoinsLose;
    if (result == MiniGameResult::Win) base = cfg::CoinsWin;
    else if (result == MiniGameResult::Draw) base = cfg::CoinsDraw;
    const float factor = cfg::MiniGameCoinFactor[static_cast<std::size_t>(kind)];
    return static_cast<int>(std::lround(static_cast<float>(base) * factor));
}

PokeResult ActionController::poke(Creature& creature) {
    return creature.provoke() ? PokeResult::Bite : PokeResult::Pet;
}
