#include "server/model/gameWorld.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/model/snapshots/snapshotBuilder.h"

namespace {

// Radio alrededor de PLAYER_BED dentro del cual se considera que el jugador durmió en la cama.
constexpr float BED_INTERACTION_RADIUS = 5.0f;
constexpr float ENEMY_ATTACK_RANGE = 1.5f;

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

GameInfo makeDefaultGameInfo(const GameConfig& config) {
    GameInfo info;
    info.maxPlayers = static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    info.mapId = "default";
    return info;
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
        playerService(config, gameMap),
        npcInteractions(config),
        communityCenterService(config, playerService, farm, gameMap, groundItems, chat,
                               npcInteractions),
        social(playerService, chat, npcInteractions, gameMap, groundItems),
        playerActions(config, playerService, farm, dungeon, groundItems,
                      communityCenterService.getCommunityCenter(), rng),
        clock(config.game.day_duration_seconds()) {}

bool GameWorld::addPlayer(uint16_t id, const std::string& name,
                          const CharacterAppearance& appearance) {
    const std::size_t maxPlayers =
            gameInfo.maxPlayers == 0 ? config.game.max_players : gameInfo.maxPlayers;
    return playerService.addPlayer(id, name, appearance, maxPlayers);
}

void GameWorld::removePlayer(uint16_t id) {
    playerService.removePlayer(id);
    social.closeNpcChat(id);
}

void GameWorld::disconnectPlayer(uint16_t id) {
    playerService.disconnectPlayer(id);
    social.closeNpcChat(id);
}

bool GameWorld::reconnectPlayer(uint16_t oldId, uint16_t newId) {
    return playerService.reconnectPlayer(oldId, newId);
}

Player* GameWorld::getPlayer(uint16_t id) { return playerService.getPlayer(id); }

const Player* GameWorld::getPlayer(uint16_t id) const { return playerService.getPlayer(id); }

std::optional<uint16_t> GameWorld::findPlayerByName(const std::string& name) const {
    return playerService.findPlayerByName(name);
}

bool GameWorld::isPlayerConnected(uint16_t id) const {
    return playerService.isPlayerConnected(id);
}

GameInfo GameWorld::toGameInfo() const {
    GameInfo info = gameInfo;
    if (info.maxPlayers == 0) {
        info.maxPlayers =
                static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    }
    info.currentPlayers = static_cast<uint8_t>(playerService.getConnectedPlayerCount());
    info.isMultiplayer = mode == GameMode::MULTIPLAYER;
    return info;
}

bool GameWorld::movePlayer(uint16_t id, float dx, float dy, float deltaTime) {
    return playerService.movePlayer(id, dx, dy, deltaTime);
}

bool GameWorld::movePlayerByCommand(uint16_t id, float dx, float dy) {
    return playerService.movePlayerByCommand(id, dx, dy);
}

bool GameWorld::changePlayerZone(uint16_t id, const MapPosition& destination) {
    Player* player = getPlayer(id);
    if (player == nullptr || !GameMap::isPositionWalkable(destination)) {
        return false;
    }

    const MapPosition previous = player->getMapPosition();
    const bool wasInDungeon = previous.zone == MapZone::DUNGEON;
    const bool entersDungeon = destination.zone == MapZone::DUNGEON;
    const bool changesDungeonLevel =
            wasInDungeon && (!entersDungeon || destination.dungeonLevel != previous.dungeonLevel);

    if (changesDungeonLevel) {
        handleBundleEvent(BundleId::COMBAT,
                          communityCenterService.getCommunityCenter().leaveDungeonLevel(id));
    }

    player->setMapPosition(destination);
    gameMap.updatePlayerPosition(id, destination);

    if (entersDungeon && (!wasInDungeon || destination.dungeonLevel != previous.dungeonLevel)) {
        communityCenterService.getCommunityCenter().enterDungeonLevel(
                id, destination.dungeonLevel, levelHasSkull(destination.dungeonLevel));
    }
    return true;
}

bool GameWorld::plantCrop(uint16_t playerId, CropSpecies species) {
    return playerActions.plantCrop(playerId, species);
}

bool GameWorld::useTool(uint16_t playerId, Tools tool) {
    return playerActions.useTool(playerId, tool);
}

bool GameWorld::harvestCrop(uint16_t playerId) { return playerActions.harvestCrop(playerId); }

bool GameWorld::collectAnimalProduct(uint16_t playerId) {
    return playerActions.collectAnimalProduct(playerId);
}

bool GameWorld::attack(uint16_t playerId, Direction direction) {
    const PlayerActionService::AttackResult result = playerActions.attack(playerId, direction);
    if (result.bundleEvent.has_value()) {
        handleBundleEvent(BundleId::COMBAT, *result.bundleEvent);
    }
    return result.success;
}

bool GameWorld::interactWithNpc(uint16_t playerId, PointOfInterest poi) {
    const Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId)) {
        return false;
    }

    if (poi == PointOfInterest::COMMUNITY_CENTER_ENTRANCE) {
        return communityCenterService.inspectCommunityCenter(playerId);
    }

    return social.interactWithMerchant(playerId, poi);
}

bool GameWorld::sendNpcChat(uint16_t playerId, const std::string& text) {
    return social.sendNpcChat(playerId, text);
}

void GameWorld::closeNpcChat(uint16_t playerId) { social.closeNpcChat(playerId); }

bool GameWorld::donateBundleItem(uint16_t playerId, BundleId bundle, uint8_t slot,
                                 uint8_t quantity) {
    const CommunityCenterService::DonationOutcome outcome =
            communityCenterService.donateBundleItem(playerId, bundle, slot, quantity);
    if (outcome.allCompleted) {
        finish();
    }
    return outcome.success;
}

bool GameWorld::donateMoney(uint16_t playerId, uint32_t amount) {
    const CommunityCenterService::DonationOutcome outcome =
            communityCenterService.donateMoney(playerId, amount);
    if (outcome.allCompleted) {
        finish();
    }
    return outcome.success;
}

bool GameWorld::selectSlot(uint16_t playerId, uint8_t slot) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId)) {
        return false;
    }
    return player->selectSlot(slot);
}

bool GameWorld::acceptEndDay(uint16_t playerId) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId)) {
        return false;
    }
    player->setReadyForNextDay(true);
    return true;
}

bool GameWorld::sendChat(uint16_t senderId, const std::string& text) {
    return social.sendChat(senderId, text);
}

bool GameWorld::sendBroadcastChat(uint16_t senderId, const std::string& text) {
    return social.sendBroadcastChat(senderId, text);
}

bool GameWorld::sendPrivateChat(uint16_t senderId, const std::string& recipientName,
                                const std::string& text) {
    return social.sendPrivateChat(senderId, recipientName, text);
}

bool GameWorld::offerGift(uint16_t senderId, uint16_t recipientId, uint8_t slot, uint8_t quantity) {
    return social.offerGift(senderId, recipientId, slot, quantity);
}

bool GameWorld::respondToGift(uint16_t recipientId, uint32_t giftId, bool accept) {
    return social.respondToGift(recipientId, giftId, accept);
}

void GameWorld::cancelGiftsFor(uint16_t playerId) { social.cancelGiftsFor(playerId); }

std::vector<PendingChat> GameWorld::takePendingChats() { return social.takePendingChats(); }

std::vector<PendingGiftOffer> GameWorld::takePendingGiftOffers() {
    return social.takePendingGiftOffers();
}

std::vector<PendingGiftResult> GameWorld::takePendingGiftResults() {
    return social.takePendingGiftResults();
}

bool GameWorld::checkAllPlayersReady() const {
    bool hasConnectedPlayer = false;

    for (const auto& [id, player]: playerService.getPlayers()) {
        if (!isPlayerConnected(id)) {
            continue;
        }
        hasConnectedPlayer = true;
        if (!player.isReadyForNextDay() && !player.getIsUnconscious()) {
            return false;
        }
    }
    return hasConnectedPlayer;
}

void GameWorld::advanceToNextDay() {
    clock.advanceToNextDay();
    const uint32_t day = clock.getCurrentDay();

    npcInteractions.setDay(day);
    communityCenterService.onDayAdvanced(day);

    farm.advanceDay();
    dungeon.resetSpawns();

    for (auto& [id, player]: playerService.getPlayers()) {
        if (player.getMapPosition().zone == MapZone::DUNGEON) {
            handleBundleEvent(
                    BundleId::COMBAT,
                    communityCenterService.getCommunityCenter().leaveDungeonLevel(id));
        }
    }

    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    for (auto& [id, player]: playerService.getPlayers()) {
        // Solo recupera el 100% si confirmó que quiere terminar el día, estaba consciente y en la
        // cama antes de terminar el día.
        const bool sleptInBed =
                player.isReadyForNextDay() && !player.getIsUnconscious() &&
                GameMap::isInInteractionRange(player.getMapPosition(), bed, BED_INTERACTION_RADIUS);
        player.startNewDay(sleptInBed);
        player.setMapPosition(bed);
        gameMap.updatePlayerPosition(id, bed);
    }
}

void GameWorld::updateTick(float deltaTime) {
    if (playerService.getPlayers().empty()) {
        return;
    }

    if (state == GameState::DAY_ENDING) {
        if (dayEndSaveCallback) {
            dayEndSaveCallback(makeSnapshot(std::nullopt, true));
        }
        advanceToNextDay();
        state = GameState::ACTIVE;
        collectFarmNotifications();
        snapshotTickId++;
        return;
    }

    if (state != GameState::ACTIVE) {
        return;
    }

    clock.advance(deltaTime);

    playerService.advanceMoveBudgets(deltaTime);

    farm.updateTick(deltaTime);
    dungeon.updateTick(deltaTime);
    updateEnemyCombat(deltaTime);

    for (const auto& [id, player]: playerService.getPlayers()) {
        gameMap.updatePlayerPosition(id, player.getMapPosition());
    }

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    // El avance se completa en el siguiente tick para que el cliente reciba el estado de cierre.
    if (clock.isDayComplete() || checkAllPlayersReady()) {
        state = GameState::DAY_ENDING;
    }

    collectFarmNotifications();
    snapshotTickId++;
}

void GameWorld::updateEnemyCombat(float deltaTime) {
    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        DungeonLevel& dungeonLevel = dungeon.getLevel(level);

        for (auto& enemy: dungeonLevel.getEnemies()) {
            if (enemy->getIsDead()) {
                continue;
            }

            // Busca el jugador consciente y conectado mas cercano en este nivel.
            Player* target = nullptr;
            float nearestDistance = 0.0f;
            for (auto& [id, player]: playerService.getPlayers()) {
                if (!isPlayerConnected(id) || player.getIsUnconscious()) {
                    continue;
                }
                const MapPosition& position = player.getMapPosition();
                if (position.zone != MapZone::DUNGEON || position.dungeonLevel != level) {
                    continue;
                }

                const float distance = distanceBetween(enemy->getPosition(), position.position);
                if (target == nullptr || distance < nearestDistance) {
                    target = &player;
                    nearestDistance = distance;
                }
            }

            if (target == nullptr) {
                continue;
            }

            if (nearestDistance > ENEMY_ATTACK_RANGE) {
                enemy->moveTowards(target->getPosition(), deltaTime);
                continue;
            }

            if (enemy->canAttack()) {
                const float damage = enemy->getAttackDamage();
                target->takeDamage(damage);
                if (damage > 0.0f) {
                    communityCenterService.getCommunityCenter().registerPlayerDamage(
                            target->getId());
                }
                enemy->resetAttackCooldown();
            }
        }
    }
}

bool GameWorld::levelHasSkull(uint8_t dungeonLevel) {
    if (dungeonLevel < DUNGEON_MIN_LEVEL || dungeonLevel > DUNGEON_MAX_LEVEL) {
        return false;
    }
    const auto& enemies = dungeon.getLevel(dungeonLevel).getEnemies();
    return std::any_of(enemies.begin(), enemies.end(), [](const auto& enemy) {
        return !enemy->getIsDead() && (enemy->getType() == EnemyType::SKULL_BLUE_FLAME ||
                                       enemy->getType() == EnemyType::SKULL_GREEN_FLAME);
    });
}

void GameWorld::handleBundleEvent(BundleId id, const BundleEvent& event) {
    if (communityCenterService.handleBundleEvent(id, event)) {
        finish();
    }
}

void GameWorld::collectFarmNotifications() {
    for (const Notification& notification: farm.takeNotifications()) {
        queueNotification(notification);
    }
}

void GameWorld::queueNotification(const Notification& notification) {
    notifications.push(notification);
}

std::vector<Notification> GameWorld::takeNotifications() { return notifications.takePending(); }

Snapshot GameWorld::makeSnapshot(std::optional<uint16_t> viewerId, bool includeDisconnected) const {
    SnapshotContext context{snapshotTickId,
                            static_cast<uint16_t>(clock.getCurrentDay()),
                            clock.getHour(),
                            clock.getMinute(),
                            gameInfo.mapId,
                            state == GameState::DAY_ENDING,
                            state == GameState::FINISHED,
                            communityCenterService.getCommunityCenter(),
                            playerService.getPlayers(),
                            playerService.getConnectedPlayers(),
                            farm,
                            dungeon,
                            groundItems.getItems()};
    return SnapshotBuilder(std::move(context)).build(viewerId, includeDisconnected);
}

void GameWorld::setDayEndSaveCallback(DayEndSaveCallback callback) {
    dayEndSaveCallback = std::move(callback);
}

void GameWorld::setLastSnapshot(Snapshot snapshot) { lastSnapshot = std::move(snapshot); }

bool GameWorld::executeGameCommand(uint16_t clientId, GameCommand& command) {
    if (state != GameState::ACTIVE && state != GameState::DAY_ENDING) {
        return false;
    }

    if (getPlayer(clientId) == nullptr || !isPlayerConnected(clientId)) {
        return false;
    }

    command.execute(*this);
    return true;
}
