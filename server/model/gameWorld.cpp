#include "server/model/gameWorld.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/ItemId.h"
#include "common/constants/model/PointOfInterest.h"
#include "server/constants/model/TileGrid.h"
#include "server/contracts/persistence/SaveError.h"
#include "server/model/items/itemFactory.h"
#include "server/model/map/worldMapCatalog.h"
#include "server/model/persistence/ItemConversion.h"
#include "server/model/snapshots/snapshotBuilder.h"

namespace {

GameInfo makeDefaultGameInfo(const GameConfig& config) {
    GameInfo info;
    info.maxPlayers = static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    info.mapId = config.maps.default_map;
    return info;
}

std::shared_ptr<const WorldMap> loadDefaultWorld(const GameConfig& config) {
    WorldMapCatalog catalog(config.maps, config.game.max_players);
    return catalog.get(config.maps.default_map);
}

}  // namespace

GameWorld::GameWorld(const GameConfig& config):
        GameWorld(config, GameMode::SINGLE_PLAYER, makeDefaultGameInfo(config),
                  loadDefaultWorld(config)) {}

GameWorld::GameWorld(const GameConfig& config, GameMode mode, GameInfo gameInfo,
                     std::shared_ptr<const WorldMap> world):
        config(config),
        gameInfo(std::move(gameInfo)),
        mode(mode),
        farm(config),
        dungeon(config, *world),
        gameMap(world),
        playerService(config, gameMap),
        animalTrades(config, farm),
        npcInteractions(config, &animalTrades),
        worldObjects(playerService),
        communityCenterService(config, playerService, farm, gameMap, groundItems, chat,
                               npcInteractions),
        cheats(*this, communityCenterService, farm),
        social(playerService, chat, npcInteractions, gameMap, groundItems,
               config.player.merchant_energy_cost),
        playerActions(config, playerService, farm, dungeon, groundItems,
                      communityCenterService.getCommunityCenter(), rng),
        clock(config.game.day_duration_seconds()),
        progression(clock, playerService, gameMap, farm, dungeon, npcInteractions,
                    communityCenterService) {
    // Los animales de la granja solo caminan por celdas transitables de la zona de la granja.
    farm.setWalkableCheck([this](const Position& position) {
        return gameMap.isPositionWalkable(MapPosition{position, MapZone::FARM, 0});
    });
}

bool GameWorld::interactWithChest(uint16_t playerId, uint16_t chestId, uint8_t playerSlot,
                                  uint8_t chestSlot, uint8_t quantity, bool deposit) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId) ||
        player->getIsUnconscious() || quantity == 0) {
        return false;
    }
    const MapPosition& where = player->getMapPosition();
    if (where.zone != MapZone::DUNGEON) {
        return worldObjects.interactWithChest(playerId, chestId, playerSlot, chestSlot, quantity,
                                              deposit);
    }
    if (where.dungeonLevel < DUNGEON_MIN_LEVEL || where.dungeonLevel > DUNGEON_MAX_LEVEL ||
        deposit) {
        return false;
    }
    DungeonLevel& level = dungeon.getLevel(where.dungeonLevel);
    const auto& treasures = level.getTreasures();
    const auto it = std::find_if(treasures.begin(), treasures.end(),
                                 [chestId](const auto& chest) { return chest.id == chestId; });
    if (it == treasures.end() ||
        !GameMap::isInInteractionRange(where, {it->position, MapZone::DUNGEON, where.dungeonLevel},
                                       1.5F)) {
        return false;
    }
    const uint32_t gold = level.claimTreasure(chestId);
    if (gold == 0) {
        return false;
    }
    player->addGoldenCoins(gold);
    return true;
}

bool GameWorld::respawnPlayer(uint16_t playerId) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || !playerService.isPlayerConnected(playerId) ||
        !player->getIsUnconscious()) {
        return false;
    }
    // En multijugador nadie reaparece a voluntad: el cambio de día revive a todos los caídos con
    // la mitad de recursos (startNewDay(false)), que es exactamente lo esperado.
    if (mode == GameMode::MULTIPLAYER) {
        return false;
    }
    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    player->revive(0.5F, 0.5F);
    player->setMapPosition(bed);
    gameMap.updatePlayerPosition(playerId, bed);
    return true;
}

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
    if (!playerService.reconnectPlayer(oldId, newId)) {
        return false;
    }

    communityCenterService.getCommunityCenter().remapPlayerId(oldId, newId);
    social.remapPlayerId(oldId, newId);
    return true;
}

std::optional<uint16_t> GameWorld::findPlayerByName(const std::string& name) const {
    return playerService.findPlayerByName(name);
}

bool GameWorld::isPlayerConnected(uint16_t id) const { return playerService.isPlayerConnected(id); }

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
    return applyMove(id, playerService.movePlayer(id, dx, dy, deltaTime));
}

bool GameWorld::movePlayerByCommand(uint16_t id, float dx, float dy, bool running) {
    Player* player = playerService.getPlayer(id);
    const MapPosition previous = player != nullptr ? player->getMapPosition() : MapPosition{};

    const PlayerService::MoveResult result = playerService.movePlayerByCommand(id, dx, dy, running);
    if (!result.moved || result.portal.has_value() || player == nullptr) {
        return applyMove(id, result);
    }

    // Las rocas están en celdas caminables del mapa: sin este chequeo el jugador podía meterse
    // dentro del sprite. Se pican desde la celda de al lado, así que bloquearlas no rompe la
    // minería.
    const MapPosition current = player->getMapPosition();
    const float length = std::hypot(dx, dy);
    const Position probe = length > 0.001F ? Position{current.position.x + dx / length * 0.5F,
                                                      current.position.y + dy / length * 0.5F} :
                                             current.position;
    if (current.zone == MapZone::DUNGEON && current.dungeonLevel >= DUNGEON_MIN_LEVEL &&
        current.dungeonLevel <= DUNGEON_MAX_LEVEL &&
        dungeon.getLevel(current.dungeonLevel).findUnminedRockAt(probe) != nullptr) {
        player->setMapPosition(previous);
        gameMap.updatePlayerPosition(id, previous);
        return false;
    }
    return applyMove(id, result);
}

bool GameWorld::faceDirection(uint16_t id, Direction direction) {
    return playerService.withPlayer(
            id, [direction](Player& player) { player.setFacingDirection(direction); });
}

// Si el paso cruzó una puerta o escalera el cambio de zona lo hace el mundo (no el servicio de
// jugadores), porque entrar o salir de la mazmorra dispara reglas del centro comunitario.
bool GameWorld::applyMove(uint16_t id, const PlayerService::MoveResult& result) {
    if (!result.moved) {
        return false;
    }
    if (result.portal.has_value()) {
        return changePlayerZone(id, *result.portal);
    }
    return true;
}

bool GameWorld::changePlayerZone(uint16_t id, const MapPosition& destination) {
    const WorldProgressionService::ZoneChangeResult result =
            progression.changePlayerZone(id, destination);
    if (result.success) {
        playerService.setPortalCooldown(id);
    }
    if (result.allBundlesCompleted) {
        finish();
    }
    return result.success;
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
    if (!hasPlayer(playerId) || !isPlayerConnected(playerId)) {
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
    return playerService.selectSlot(playerId, slot);
}

bool GameWorld::acceptEndDay(uint16_t playerId) { return playerService.acceptEndDay(playerId); }

bool GameWorld::setSleeping(uint16_t playerId, bool sleeping) {
    if (state != GameState::ACTIVE) {
        return false;
    }
    return progression.setSleeping(playerId, sleeping);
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

bool GameWorld::dropItem(uint16_t playerId, uint8_t slot, uint8_t quantity) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() || quantity == 0) {
        return false;
    }
    const auto stack = player->getInventorySlot(slot);
    if (!stack.has_value() || stack->item.isTool) {
        return false;  // las herramientas no se pueden tirar
    }

    const uint8_t amount = std::min(quantity, stack->quantity);
    if (!player->removeItem(slot, amount)) {
        return false;
    }

    // Cae en la celda de enfrente (así se la puede levantar sin pararse encima); si ahí no se
    // puede, cae a los pies del jugador.
    const MapPosition here = player->getMapPosition();
    const Position ahead = TileGrid::adjacent(here.position, player->getFacingDirection());
    const MapPosition front{Position{std::floor(ahead.x) + 0.5F, std::floor(ahead.y) + 0.5F},
                            here.zone, here.dungeonLevel};
    ItemStack dropped = *stack;
    dropped.quantity = amount;
    groundItems.drop(dropped, gameMap.isPositionWalkable(front) ? front : here);
    return true;
}

bool GameWorld::placeDecoration(uint16_t playerId, uint8_t slot, const Position& position) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const auto stack = player->getInventorySlot(slot);
    if (!stack.has_value()) {
        return false;
    }

    // Cofres y muebles se colocan en la granja o en la cabaña, según dónde esté el jugador.
    const MapZone zone = player->getMapPosition().zone;
    const bool canDecorateZone = zone == MapZone::FARM || zone == MapZone::CABIN;

    if (stack->item.type == ItemType::CHEST) {
        const MapPosition target{position, zone, 0};
        const bool occupied =
                std::any_of(worldObjects.getChests().begin(), worldObjects.getChests().end(),
                            [&](const auto& chest) {
                                return chest.getZone() == zone &&
                                       TileGrid::sameTile(chest.getPosition(), position);
                            }) ||
                std::any_of(worldObjects.getDecorations().begin(),
                            worldObjects.getDecorations().end(), [&](const auto& decoration) {
                                return decoration.zone == zone &&
                                       TileGrid::sameTile(decoration.position, position);
                            });
        if (!canDecorateZone || !gameMap.isPositionWalkable(target) || occupied) {
            return false;
        }
        worldObjects.addChest(position, zone);
        return player->removeItem(slot, 1);
    }

    if (stack->item.type != ItemType::ANIMAL) {
        if (!canDecorateZone) {
            return false;
        }
        return worldObjects.placeDecoration(playerId, slot, position, zone);
    }

    const AnimalType type = static_cast<ItemId>(stack->item.id) == ItemId::COW ?
                                    AnimalType::COW :
                                    AnimalType::CHICKEN;
    // El animal queda en el centro de la celda elegida.
    const Position center{position.x + 0.5F, position.y + 0.5F};
    const MapPosition target{center, MapZone::FARM, 0};
    if (player->getMapPosition().zone != MapZone::FARM || !gameMap.isPositionWalkable(target) ||
        !farm.addAnimal(type, center)) {
        return false;
    }
    return player->removeItem(slot, 1);
}

bool GameWorld::moveDecoration(uint16_t playerId, uint16_t objectId, uint8_t objectType,
                               const Position& position) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }
    const MapPosition target{position, zone, 0};
    if (!gameMap.isPositionWalkable(target)) {
        return false;
    }

    const auto& decorations = worldObjects.getDecorations();
    const auto& chests = worldObjects.getChests();
    const auto occupied = [&](uint16_t ignoreId, bool ignoreChest) {
        const bool chestBusy =
                ignoreChest ? false :
                              std::any_of(chests.begin(), chests.end(), [&](const Chest& chest) {
                                  return chest.getId() != ignoreId && chest.getZone() == zone &&
                                         TileGrid::sameTile(chest.getPosition(), position);
                              });
        return chestBusy ||
               std::any_of(decorations.begin(), decorations.end(), [&](const PlacedDecoration& d) {
                   return d.id != ignoreId && d.zone == zone &&
                          TileGrid::sameTile(d.position, position);
               });
    };

    const EntityType type = static_cast<EntityType>(objectType);
    if (type == EntityType::CHEST) {
        const auto it =
                std::find_if(chests.begin(), chests.end(), [objectId, zone](const Chest& c) {
                    return c.getId() == objectId && c.getZone() == zone;
                });
        if (it == chests.end() || occupied(objectId, true)) {
            return false;
        }
        return worldObjects.moveChest(objectId, position);
    }
    if (type != EntityType::DECORATION) {
        return false;
    }
    const auto it = std::find_if(decorations.begin(), decorations.end(),
                                 [objectId, zone](const PlacedDecoration& decoration) {
                                     return decoration.id == objectId && decoration.zone == zone;
                                 });
    if (it == decorations.end() || occupied(objectId, false)) {
        return false;
    }
    return worldObjects.moveDecoration(objectId, position);
}

bool GameWorld::pickupObject(uint16_t playerId, uint16_t objectId, uint8_t objectType) {
    Player* player = playerService.getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }
    const MapZone zone = player->getMapPosition().zone;
    if (zone != MapZone::FARM && zone != MapZone::CABIN) {
        return false;
    }

    const EntityType type = static_cast<EntityType>(objectType);
    uint16_t itemId = 0;
    if (type == EntityType::CHEST) {
        const auto& chests = worldObjects.getChests();
        const auto it =
                std::find_if(chests.begin(), chests.end(), [objectId, zone](const Chest& c) {
                    return c.getId() == objectId && c.getZone() == zone;
                });
        // Guardar un cofre con contenido perdería sus ítems: solo se permite vacío.
        if (it == chests.end() || !it->isEmpty()) {
            return false;
        }
        itemId = static_cast<uint16_t>(ItemId::CHEST);
    } else if (type == EntityType::DECORATION) {
        const auto& decorations = worldObjects.getDecorations();
        const auto it =
                std::find_if(decorations.begin(), decorations.end(),
                             [objectId, zone](const PlacedDecoration& decoration) {
                                 return decoration.id == objectId && decoration.zone == zone;
                             });
        if (it == decorations.end()) {
            return false;
        }
        itemId = it->itemId;
    } else {
        return false;
    }

    const auto item = ItemFactory::createFromCatalog(itemId, QualityLevel::BASE);
    if (!item.has_value()) {
        return false;
    }
    const ItemStack stack{*item, 1};
    if (!player->canAddItem(stack)) {
        return false;
    }
    const bool removed = type == EntityType::CHEST ? worldObjects.removeChest(objectId) :
                                                     worldObjects.removeDecoration(objectId);
    return removed && player->addItem(stack);
}

void GameWorld::updateTick(float deltaTime) {
    if (playerService.getPlayers().empty()) {
        return;
    }

    if (state == GameState::DAY_ENDING) {
        if (dayEndSaveCallback) {
            dayEndSaveCallback(makeSnapshot(std::nullopt, true));
        }
        if (progression.advanceToNextDay()) {
            finish();
        }
        if (state != GameState::FINISHED) {
            state = GameState::ACTIVE;
        }
        collectFarmNotifications();
        snapshotTickId++;
        return;
    }

    if (state != GameState::ACTIVE) {
        return;
    }

    clock.advance(deltaTime);

    playerService.advanceMoveBudgets(deltaTime);
    playerService.advanceActions(deltaTime);

    social.closeOutOfRangeNpcChats();

    farm.updateTick(deltaTime);
    dungeon.updateTick(deltaTime);
    progression.updateEnemyCombat(deltaTime);

    for (const auto& [id, player]: playerService.getPlayers()) {
        gameMap.updatePlayerPosition(id, player.getMapPosition());
    }

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    // El avance se completa en el siguiente tick para que el cliente reciba el estado de cierre.
    if (clock.isDayComplete() || progression.checkAllPlayersReady(mode == GameMode::MULTIPLAYER)) {
        state = GameState::DAY_ENDING;
    }

    collectFarmNotifications();
    snapshotTickId++;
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
    SnapshotContext context{.tickId = snapshotTickId,
                            .dayNumber = static_cast<uint16_t>(clock.getCurrentDay()),
                            .hour = clock.getHour(),
                            .minute = clock.getMinute(),
                            .mapId = gameInfo.mapId,
                            .isDayEnding = state == GameState::DAY_ENDING,
                            .isGameWon = state == GameState::FINISHED,
                            .communityCenter = communityCenterService.getCommunityCenter(),
                            .players = playerService.getPlayers(),
                            .connectedPlayers = playerService.getConnectedPlayers(),
                            .farm = farm,
                            .dungeon = dungeon,
                            .groundItems = groundItems.getItems(),
                            .chests = worldObjects.getChests(),
                            .decorations = worldObjects.getDecorations()};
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

    if (!hasPlayer(clientId) || !isPlayerConnected(clientId)) {
        return false;
    }

    command.execute(*this);
    return true;
}
