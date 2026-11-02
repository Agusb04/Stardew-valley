#include "server/model/gameWorld.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "common/constants/model/PointOfInterest.h"

namespace {

// Radio alrededor de PLAYER_BED dentro del cual se considera que el jugador durmió en la cama.
constexpr float BED_INTERACTION_RADIUS = 5.0f;

}  // namespace

GameWorld::GameWorld(const GameConfig& config):
        config(config),
        farm(config),
        dungeon(config),
        dayDurationSeconds(config.game.day_duration_seconds()) {}

bool GameWorld::addPlayer(uint16_t id, const std::string& name) {
    if (players.size() >= config.game.max_players)
        return false;

    std::uniform_int_distribution<uint32_t> goldDist(config.player.initial_gold_min,
                                                     config.player.initial_gold_max);
    const uint32_t initialGold = goldDist(rng);

    const MapPosition spawn = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    const auto [playerIt, inserted] =
            players.try_emplace(id, id, name, spawn.position, initialGold, config.player);
    if (!inserted) {
        return false;
    }

    playerIt->second.setMapPosition(spawn);
    gameMap.updatePlayerPosition(id, spawn);
    return true;
}

void GameWorld::removePlayer(uint16_t id) {
    players.erase(id);
    gameMap.removePlayer(id);
}

bool GameWorld::movePlayer(uint16_t id, float dx, float dy, float deltaTime) {
    Player* player = getPlayer(id);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }

    MapPosition next = player->getMapPosition();
    const float speed = player->getMovementSpeed() * player->getSpeedMultiplier();
    next.position.x += dx * speed * deltaTime;
    next.position.y += dy * speed * deltaTime;

    if (!GameMap::isPositionWalkable(next)) {
        return false;
    }

    player->setMapPosition(next);
    gameMap.updatePlayerPosition(id, next);
    return true;
}

bool GameWorld::changePlayerZone(uint16_t id, const MapPosition& destination) {
    Player* player = getPlayer(id);
    if (player == nullptr || !GameMap::isPositionWalkable(destination)) {
        return false;
    }

    player->setMapPosition(destination);
    gameMap.updatePlayerPosition(id, destination);
    return true;
}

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

    farm.advanceDay();
    dungeon.resetSpawns();

    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    for (auto& [id, player]: players) {
        // Solo recupera el 100% si estaba consciente y en la cama antes de terminar el día.
        const bool sleptInBed =
                !player.getIsUnconscious() &&
                GameMap::isInInteractionRange(player.getMapPosition(), bed, BED_INTERACTION_RADIUS);
        player.startNewDay(sleptInBed);
        player.setMapPosition(bed);
        gameMap.updatePlayerPosition(id, bed);
    }
}

void GameWorld::updateTick(float deltaTime) {
    if (players.empty())
        return;

    currentDayTimeSeconds += deltaTime;

    farm.updateTick(deltaTime);
    dungeon.updateTick(deltaTime);

    for (const auto& [id, player]: players) {
        gameMap.updatePlayerPosition(id, player.getMapPosition());
    }

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    if (currentDayTimeSeconds >= dayDurationSeconds || checkAllPlayersReady()) {
        advanceToNextDay();
    }
}

uint8_t GameWorld::getHour() const {
    const float secondsPerHour = getSecondsPerGameHour();
    if (secondsPerHour <= 0.0f) {
        return 6;
    }

    const int elapsedHours = static_cast<int>(currentDayTimeSeconds / secondsPerHour);
    return static_cast<uint8_t>((6 + elapsedHours) % 24);
}

uint8_t GameWorld::getMinute() const {
    const float secondsPerHour = getSecondsPerGameHour();
    if (secondsPerHour <= 0.0f) {
        return 0;
    }

    const float elapsedHours = currentDayTimeSeconds / secondsPerHour;
    const float fractionalHour = elapsedHours - std::floor(elapsedHours);
    const int minute = static_cast<int>(fractionalHour * 60.0f);
    return static_cast<uint8_t>(std::clamp(minute, 0, 59));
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
