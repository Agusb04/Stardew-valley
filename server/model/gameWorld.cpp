#include "server/model/gameWorld.h"

#include <string>

namespace {

// Reemplazar por el spawn de la granja cuando GameWorld integre GameMap.
constexpr Position FARM_SPAWN_POSITION{0.0f, 0.0f};

}  // namespace

GameWorld::GameWorld(const GameConfig& config):
        config(config), dayDurationSeconds(config.game.day_duration_seconds()) {}

bool GameWorld::addPlayer(uint16_t id, const std::string& name) {
    if (players.size() >= config.game.max_players)
        return false;

    std::uniform_int_distribution<uint32_t> goldDist(config.player.initial_gold_min,
                                                     config.player.initial_gold_max);
    const uint32_t initialGold = goldDist(rng);

    return players.try_emplace(id, id, name, FARM_SPAWN_POSITION, initialGold, config.player)
            .second;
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


bool GameWorld::executeGameCommand(uint16_t clientId, GameCommand& command) {
    auto playerIt = players.find(clientId);
    if (playerIt == players.end()) {
        return false;
    }
    if (!playerIt->second.isReadyForNextDay()) {
        return false;
    }
    command.execute(*this);
    return true;
}
