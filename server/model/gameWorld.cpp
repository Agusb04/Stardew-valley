#include "server/model/gameWorld.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "common/constants/model/PlayerState.h"
#include "common/constants/model/PointOfInterest.h"

namespace {

// Radio alrededor de PLAYER_BED dentro del cual se considera que el jugador durmió en la cama.
constexpr float BED_INTERACTION_RADIUS = 5.0f;

GameInfo makeDefaultGameInfo(const GameConfig& config) {
    GameInfo info;
    info.maxPlayers = static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    return info;
}

uint16_t toU16(float value) {
    if (value < 0.0f || value > 65536.0f) {
        return static_cast<uint16_t>(0);
    }
    return static_cast<uint16_t>(value);
}

PlayerState playerStateOf(const Player& player) {
    if (player.getIsUnconscious()) {
        return PlayerState::UNCONSCIOUS;
    }
    if (player.getHealth() <= player.getMaxHealth() * 0.2f) {
        return PlayerState::WEAKENED;
    }
    if (player.getEnergy() <= player.getMaxEnergy() * 0.1f) {
        return PlayerState::TIRED;
    }
    return PlayerState::NORMAL;
}

}  // namespace

GameWorld::GameWorld(const GameConfig& config):
        GameWorld(config, GameMode::SINGLE_PLAYER, makeDefaultGameInfo(config)) {}

GameWorld::GameWorld(const GameConfig& config, GameMode mode, GameInfo gameInfo):
        config(config),
        gameInfo(std::move(gameInfo)),
        mode(mode),
        farm(config),
        dungeon(config),
        dayDurationSeconds(config.game.day_duration_seconds()) {}

bool GameWorld::addPlayer(uint16_t id, const std::string& name) {
    const std::size_t maxPlayers =
            gameInfo.maxPlayers == 0 ? config.game.max_players : gameInfo.maxPlayers;
    if (players.size() >= maxPlayers)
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
    connectedPlayers.insert(id);
    return true;
}

void GameWorld::removePlayer(uint16_t id) {
    players.erase(id);
    connectedPlayers.erase(id);
    gameMap.removePlayer(id);
}

void GameWorld::disconnectPlayer(uint16_t id) { connectedPlayers.erase(id); }

bool GameWorld::reconnectPlayer(uint16_t oldId, uint16_t newId) {
    if (oldId == newId) {
        if (players.find(oldId) == players.end()) {
            return false;
        }
        connectedPlayers.insert(oldId);
        return true;
    }
    if (players.count(newId) != 0) {
        return false;
    }

    auto node = players.extract(oldId);
    if (node.empty()) {
        return false;
    }

    Player& player = node.mapped();
    const MapPosition position = player.getMapPosition();
    player.setId(newId);
    node.key() = newId;
    players.insert(std::move(node));

    connectedPlayers.erase(oldId);
    connectedPlayers.insert(newId);

    gameMap.removePlayer(oldId);
    gameMap.updatePlayerPosition(newId, position);
    return true;
}

Player* GameWorld::getPlayer(uint16_t id) {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

const Player* GameWorld::getPlayer(uint16_t id) const {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

std::optional<uint16_t> GameWorld::findPlayerByName(const std::string& name) const {
    for (const auto& [id, player]: players) {
        if (player.getName() == name) {
            return id;
        }
    }
    return std::nullopt;
}

bool GameWorld::isPlayerConnected(uint16_t id) const {
    return connectedPlayers.find(id) != connectedPlayers.end();
}

GameInfo GameWorld::toGameInfo() const {
    GameInfo info = gameInfo;
    if (info.maxPlayers == 0) {
        info.maxPlayers =
                static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    }
    info.currentPlayers = static_cast<uint8_t>(connectedPlayers.size());
    info.isMultiplayer = mode == GameMode::MULTIPLAYER;
    return info;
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

bool GameWorld::checkAllPlayersReady() const {
    bool hasConnectedPlayer = false;

    for (const auto& [id, player]: players) {
        if (!isPlayerConnected(id)) {
            continue;
        }
        hasConnectedPlayer = true;
        if (!player.isReadyForNextDay()) {
            return false;
        }
    }
    return hasConnectedPlayer;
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
    if (state != GameState::ACTIVE || players.empty())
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

    snapshotTickId++;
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

Snapshot GameWorld::makeSnapshot(std::optional<uint16_t> viewerId, bool includeDisconnected) const {
    Snapshot snapshot;
    snapshot.tickId = snapshotTickId;
    snapshot.dayNumber = static_cast<uint16_t>(currentDay);
    snapshot.hour = getHour();
    snapshot.minute = getMinute();
    snapshot.isGameWon = state == GameState::FINISHED;

    snapshot.players.reserve(players.size());
    for (const auto& [id, player]: players) {
        if (!includeDisconnected && !isPlayerConnected(id)) {
            continue;
        }

        PlayerDTO dto;
        dto.id = id;
        dto.name = player.getName();
        dto.x = toU16(player.getPosition().x);
        dto.y = toU16(player.getPosition().y);
        dto.direction = 0;
        dto.state = static_cast<uint8_t>(playerStateOf(player));
        dto.hp = toU16(player.getHealth());
        dto.maxHp = toU16(player.getMaxHealth());
        dto.energy = toU16(player.getEnergy());
        dto.maxEnergy = toU16(player.getMaxEnergy());
        dto.gold = player.getGoldenCoins();
        dto.selectedSlot = 0;

        if (!viewerId.has_value() || *viewerId == id) {
            for (uint8_t slot = 0; slot < INVENTORY_CAPACITY; slot++) {
                const auto stack = player.getInventorySlot(slot);
                if (!stack.has_value()) {
                    continue;
                }
                dto.inventory.push_back(ItemDTO{static_cast<uint8_t>(stack->item.id),
                                                stack->quantity,
                                                static_cast<uint8_t>(stack->item.quality)});
            }
        }

        snapshot.players.push_back(std::move(dto));
    }

    return snapshot;
}

void GameWorld::setLastSnapshot(Snapshot snapshot) { lastSnapshot = std::move(snapshot); }

bool GameWorld::executeGameCommand(uint16_t clientId, GameCommand& command) {
    if (state != GameState::ACTIVE) {
        return false;
    }

    auto playerIt = players.find(clientId);
    if (playerIt == players.end() || !isPlayerConnected(clientId)) {
        return false;
    }

    command.execute(*this);
    return true;
}
