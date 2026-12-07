#include "model/GameSession.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

GameSession::GameSession() = default;

void GameSession::newGame(const std::string& name, const Species& kind) {
    coins = cfg::StartingCoins;
    shop.reset();
    adoptNewPet(name, kind);
}

void GameSession::adoptNewPet(const std::string& name, const Species& kind) {
    creature = Creature(name.empty() ? cfg::DefaultName : name, kind);
    clock.setGameTime(0.f);   // la vitesse (mode démo) est gardée
    actions = ActionController{};
    events.clear();
    alive = true;
    wasAggressive = false;
}

bool GameSession::feed() {
    if (!alive || coins < cfg::FeedCost) return false;
    coins -= cfg::FeedCost;
    actions.feed(creature);
    return true;
}

void GameSession::clean() {
    if (alive) actions.clean(creature);
}

PokeResult GameSession::poke() {
    if (!alive) return PokeResult::Ignored;
    return actions.poke(creature);
}

int GameSession::finishMiniGame(const MiniGame& game) {
    if (!alive || !game.isOver()) return 0;
    actions.endPlay(creature, game.result());
    const int earned = coinsFor(game.result(), game.coinFactor());
    coins += earned;
    return earned;
}

PurchaseResult GameSession::buy(const std::string& itemId) {
    return shop.buy(itemId, coins, creature);
}

void GameSession::update(float realDt) {
    if (!alive) return;
    actions.update(realDt);
    creature.update(clock.advance(realDt));
    if (evolution.update(creature, clock.getGameTime())) rewardEvolution();
    checkAggressionAndDeath();
}

std::vector<GameEvent> GameSession::takeEvents() {
    return std::exchange(events, {});
}

std::optional<float> GameSession::timeToEvolution() const {
    return evolution.timeUntilNext(creature, clock.getGameTime());
}

SaveData GameSession::toSaveData() const {
    SaveData data;
    data.coins = coins;
    data.ownedDecors = shop.getOwnedDecors();
    data.decor = shop.getDecor();
    data.hasPet = alive;
    data.species = creature.getSpecies().id;
    data.name = creature.getName();
    data.hunger = creature.getNeed(NeedKind::Hunger);
    data.cleanliness = creature.getNeed(NeedKind::Cleanliness);
    data.happiness = creature.getNeed(NeedKind::Happiness);
    data.gameTime = clock.getGameTime();
    data.stage = creature.getStage();
    data.form = creature.getForm();
    return data;
}

void GameSession::loadSaveData(const SaveData& data) {
    coins = std::max(0, data.coins);
    shop.restore(data.ownedDecors, data.decor);
    creature = Creature(data.name.empty() ? cfg::DefaultName : data.name, species::byId(data.species));
    creature.setNeed(NeedKind::Hunger, data.hunger);
    creature.setNeed(NeedKind::Cleanliness, data.cleanliness);
    creature.setNeed(NeedKind::Happiness, data.happiness);
    creature.evolveTo(data.stage, data.form);
    clock.setGameTime(data.gameTime);
    actions = ActionController{};
    events.clear();
    alive = data.hasPet && !creature.isDead();
    wasAggressive = creature.isAggressive();
}

void GameSession::rewardEvolution() {
    int earned = cfg::EvolutionCoinsNeutral;
    if (creature.getForm() == EvolutionForm::Favorable) earned = cfg::EvolutionCoinsFavorable;
    if (creature.getForm() == EvolutionForm::Unfavorable) earned = cfg::EvolutionCoinsUnfavorable;
    coins += earned;
    events.push_back({GameEvent::Type::Evolved, earned});
}

void GameSession::checkAggressionAndDeath() {
    const bool aggressive = creature.isAggressive();
    if (aggressive && !wasAggressive) events.push_back({GameEvent::Type::BecameAggressive});
    wasAggressive = aggressive;

    if (creature.isDead() && !immortal) {
        alive = false;
        events.push_back({GameEvent::Type::Died});
    }
}

int GameSession::coinsFor(MiniGameResult result, float factor) {
    int base = cfg::CoinsLose;
    if (result == MiniGameResult::Win) base = cfg::CoinsWin;
    if (result == MiniGameResult::Draw) base = cfg::CoinsDraw;
    return static_cast<int>(std::lround(base * factor));
}
