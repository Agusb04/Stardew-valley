#include "server/model/gameWorld.h"

GameWorld::GameWorld(): GameWorld(GameRulesConfig{}) {}

GameWorld::GameWorld(const GameRulesConfig& config):
        dayDurationSeconds(static_cast<float>(config.day_duration_seconds())) {}

void GameWorld::addPlayer(uint16_t id, const std::string& name, Position startPosition,
                          uint32_t initialGold) {
    players.emplace(id, Player(id, name, startPosition, initialGold));
}

void GameWorld::removePlayer(uint16_t id) { players.erase(id); }

Player* GameWorld::getPlayer(uint16_t id) {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

bool GameWorld::checkAllPlayersReady() const {
    if (players.empty())
        return false;

    for (const auto& [id, player]: players) {
        if (!player.isReadyForNextDay()) {
            return false;
        }
    }
    return true;
}

void GameWorld::advanceToNextDay() {
    currentDay++;
    currentDayTimeSeconds = 0.0f;

    for (auto& [id, player]: players) {
        // Si el jugador durmio en la cama (no estaba inconsciente) recupera 100% de stats
        bool sleptInBed = !player.getIsUnconscious();
        player.startNewDay(sleptInBed);
    }
}

void GameWorld::updateTick(float deltaTime) {
    if (players.empty())
        return;

    currentDayTimeSeconds += deltaTime;

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    if (currentDayTimeSeconds >= dayDurationSeconds || checkAllPlayersReady()) {
        advanceToNextDay();
    }
}
