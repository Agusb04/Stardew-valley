#include "server/model/players/playerService.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/PointOfInterest.h"
#include "server/constants/model/MovementLimits.h"

namespace {

void faceMovement(Player& player, float dx, float dy) {
    if (dx == 0.0f && dy == 0.0f) {
        return;
    }

    if (std::abs(dx) >= std::abs(dy)) {
        player.setFacingDirection(dx < 0.0f ? Direction::LEFT : Direction::RIGHT);
    } else {
        player.setFacingDirection(dy < 0.0f ? Direction::UP : Direction::DOWN);
    }
}

}  // namespace

PlayerService::PlayerService(const GameConfig& config, GameMap& gameMap):
        config(config), gameMap(gameMap) {}

MapPosition PlayerService::bedOf(const Player& player) const {
    const std::vector<MapPosition>& beds = gameMap.getPlayerBeds();
    if (player.getBedIndex() == Player::NO_BED) {
        // Desconectado: no tiene cama asignada. Se usa la del POI sólo como posición segura.
        return gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    }
    return beds[player.getBedIndex() % beds.size()];
}

uint8_t PlayerService::firstFreeBed() const {
    const std::size_t bedCount = gameMap.getPlayerBeds().size();
    for (std::size_t bed = 0; bed < bedCount; ++bed) {
        const bool taken = std::any_of(players.begin(), players.end(), [bed](const auto& entry) {
            return entry.second.getBedIndex() != Player::NO_BED &&
                   entry.second.getBedIndex() == bed;
        });
        if (!taken) {
            return static_cast<uint8_t>(bed);
        }
    }
    // Más jugadores que camas: se reparten por vuelta.
    return static_cast<uint8_t>(players.size() % bedCount);
}

bool PlayerService::addPlayer(uint16_t id, const std::string& name,
                              const CharacterAppearance& appearance, std::size_t maxPlayers) {
    // Solo cuentan los jugadores conectados: los desconectados conservan su lugar por nombre
    // (reconexión) pero no ocupan un cupo de la partida.
    if (connectedPlayers.size() >= maxPlayers) {
        return false;
    }

    // El nombre identifica al jugador en tokens de sesión, chat privado, regalos y guardados.
    if (findPlayerByName(name).has_value()) {
        return false;
    }

    std::uniform_int_distribution<uint32_t> goldDist(config.player.initial_gold_min,
                                                     config.player.initial_gold_max);
    const uint32_t initialGold = goldDist(rng);

    const uint8_t bedIndex = firstFreeBed();
    const MapPosition spawn = gameMap.getPlayerBeds()[bedIndex % gameMap.getPlayerBeds().size()];
    const auto [playerIt, inserted] = players.try_emplace(id, id, name, spawn.position, initialGold,
                                                          config.player, appearance);
    if (!inserted) {
        return false;
    }

    playerIt->second.setBedIndex(bedIndex);
    playerIt->second.setMapPosition(spawn);
    gameMap.updatePlayerPosition(id, spawn);
    connectedPlayers.insert(id);
    return true;
}

bool PlayerService::restorePlayer(uint16_t id, const PlayerSave& save) {
    if (players.count(id) != 0) {
        return false;
    }
    const uint8_t bedIndex = firstFreeBed();
    const MapPosition spawn = gameMap.getPlayerBeds()[bedIndex % gameMap.getPlayerBeds().size()];
    Player player(id, save.name, spawn.position, 0, config.player);
    player.setBedIndex(bedIndex);
    player.restore(save);  // puede lanzar SaveError: todavía no se tocó nada del servicio
    if (player.getMapPosition().zone == MapZone::DUNGEON ||
        !gameMap.isPositionWalkable(player.getMapPosition())) {
        // La mazmorra se regenera al cargar: quien estaba adentro vuelve a la cabaña. También si
        // la posición guardada ya no se puede caminar en el mapa (por ejemplo, un guardado hecho
        // con otro mundo): empieza en la cama en vez de quedar atrapado.
        player.setMapPosition(spawn);
    }
    const MapPosition finalPosition = player.getMapPosition();
    players.emplace(id, std::move(player));
    gameMap.updatePlayerPosition(id, finalPosition);
    return true;
}

void PlayerService::removePlayer(uint16_t id) {
    players.erase(id);
    moveBudgetSeconds.erase(id);
    portalCooldownSeconds.erase(id);
    connectedPlayers.erase(id);
    gameMap.removePlayer(id);
}

void PlayerService::disconnectPlayer(uint16_t id) {
    connectedPlayers.erase(id);
    const auto it = players.find(id);
    if (it != players.end()) {
        it->second.setBedIndex(Player::NO_BED);  // la cama vuelve al pool para otro jugador
    }
}

bool PlayerService::reconnectPlayer(uint16_t oldId, uint16_t newId) {
    if (oldId == newId) {
        auto it = players.find(oldId);
        if (it == players.end()) {
            return false;
        }
        it->second.setBedIndex(firstFreeBed());  // al volver se le asigna una cama libre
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

    players.at(newId).setBedIndex(firstFreeBed());
    connectedPlayers.erase(oldId);
    connectedPlayers.insert(newId);
    moveBudgetSeconds.erase(oldId);
    portalCooldownSeconds.erase(oldId);

    gameMap.removePlayer(oldId);
    gameMap.updatePlayerPosition(newId, position);
    return true;
}

Player* PlayerService::getPlayer(uint16_t id) {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

const Player* PlayerService::getPlayer(uint16_t id) const {
    auto it = players.find(id);
    if (it != players.end()) {
        return &(it->second);
    }
    return nullptr;
}

std::optional<uint16_t> PlayerService::findPlayerByName(const std::string& name) const {
    const auto player = std::find_if(players.cbegin(), players.cend(), [&name](const auto& entry) {
        return entry.second.getName() == name;
    });
    if (player == players.cend()) {
        return std::nullopt;
    }
    return player->first;
}

bool PlayerService::isPlayerConnected(uint16_t id) const {
    return connectedPlayers.find(id) != connectedPlayers.end();
}

PlayerService::MoveResult PlayerService::movePlayer(uint16_t id, float dx, float dy,
                                                    float deltaTime, bool running) {
    Player* player = getPlayer(id);
    if (player == nullptr || player->getIsUnconscious()) {
        return {};
    }

    faceMovement(*player, dx, dy);

    const MapPosition current = player->getMapPosition();
    const float runFactor = running ? config.player.run_speed_multiplier : 1.0F;
    const float speed = player->getMovementSpeed() * player->getSpeedMultiplier() * runFactor;
    const Position next{current.position.x + dx * speed * deltaTime,
                        current.position.y + dy * speed * deltaTime};

    // El mapa decide si el paso es válido y a dónde lleva (misma zona, zona vecina o puerta).
    const std::optional<GameMap::Step> step = gameMap.resolveStep(current, next);
    if (!step.has_value()) {
        return {};
    }
    if (step->throughPortal) {
        return {true, step->destination};
    }

    if (movementBlocked && movementBlocked(current, step->destination)) {
        return {};
    }
    player->setMapPosition(step->destination);
    gameMap.updatePlayerPosition(id, step->destination);
    return {true, std::nullopt};
}

PlayerService::MoveResult PlayerService::movePlayerByCommand(uint16_t id, float dx, float dy,
                                                             bool running) {
    const auto cooldown = portalCooldownSeconds.find(id);
    if (cooldown != portalCooldownSeconds.end() && cooldown->second > 0.0F) {
        return {};
    }

    // Un jugador que todavía no tiene crédito arranca con el tope, así su primer paso no se pierde.
    float& budget =
            moveBudgetSeconds.try_emplace(id, MovementLimits::BUDGET_CAP_SECONDS).first->second;
    if (budget < MovementLimits::COMMAND_STEP_SECONDS) {
        return {};
    }
    budget -= MovementLimits::COMMAND_STEP_SECONDS;
    return movePlayer(id, dx, dy, MovementLimits::COMMAND_STEP_SECONDS, running);
}

void PlayerService::advanceMoveBudgets(float deltaTime) {
    for (auto& entry: moveBudgetSeconds) {
        entry.second = std::min(MovementLimits::BUDGET_CAP_SECONDS, entry.second + deltaTime);
    }
    for (auto& entry: portalCooldownSeconds) {
        entry.second = std::max(0.0F, entry.second - deltaTime);
    }
}

void PlayerService::advanceActions(float deltaTime) {
    for (auto& [id, player]: players) {
        static_cast<void>(id);
        player.advanceAction(deltaTime);
        player.regenerateHealth(deltaTime);
    }
}

void PlayerService::setPortalCooldown(uint16_t id) {
    portalCooldownSeconds[id] = MovementLimits::PORTAL_COOLDOWN_SECONDS;
}

bool PlayerService::selectSlot(uint16_t id, uint8_t slot) {
    Player* player = getPlayer(id);
    if (player == nullptr || !isPlayerConnected(id)) {
        return false;
    }
    return player->selectSlot(slot);
}

bool PlayerService::acceptEndDay(uint16_t id) {
    Player* player = getPlayer(id);
    if (player == nullptr || !isPlayerConnected(id)) {
        return false;
    }
    player->setReadyForNextDay(true);
    return true;
}
