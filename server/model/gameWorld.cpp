#include "server/model/gameWorld.h"

#include <algorithm>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/ItemType.h"
#include "common/items/ItemCatalog.h"
#include "server/model/snapshots/snapshotBuilder.h"
#include "server/persistence/ItemConversion.h"
#include "server/persistence/SaveError.h"

namespace {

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
        npcInteractions(config, &farm),
        communityCenterService(config, playerService, farm, gameMap, groundItems, chat,
                               npcInteractions),
        social(playerService, chat, npcInteractions, gameMap, groundItems),
        playerActions(config, playerService, farm, dungeon, groundItems,
                      communityCenterService.getCommunityCenter(), rng),
        clock(config.game.day_duration_seconds()),
        progression(clock, playerService, gameMap, farm, dungeon, npcInteractions,
                    communityCenterService) {}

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
    return playerService.movePlayer(id, dx, dy, deltaTime);
}

bool GameWorld::movePlayerByCommand(uint16_t id, float dx, float dy) {
    return playerService.movePlayerByCommand(id, dx, dy);
}

bool GameWorld::changePlayerZone(uint16_t id, const MapPosition& destination) {
    const WorldProgressionService::ZoneChangeResult result =
            progression.changePlayerZone(id, destination);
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
    progression.updateEnemyCombat(deltaTime);

    for (const auto& [id, player]: playerService.getPlayers()) {
        gameMap.updatePlayerPosition(id, player.getMapPosition());
    }

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    // El avance se completa en el siguiente tick para que el cliente reciba el estado de cierre.
    if (clock.isDayComplete() || progression.checkAllPlayersReady()) {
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

uint16_t GameWorld::addChest(const Position& position) {
    const uint16_t id = nextChestId++;
    chests.emplace_back(id, position);
    return id;
}

bool GameWorld::interactWithChest(uint16_t playerId, uint16_t chestId, uint8_t playerSlot,
                                  uint8_t chestSlot, uint8_t quantity, bool deposit) {
    if (quantity == 0) {
        return false;
    }
    const auto chestIt = std::find_if(chests.begin(), chests.end(), [chestId](const Chest& chest) {
        return chest.getId() == chestId;
    });
    if (chestIt == chests.end()) {
        return false;
    }

    Chest& chest = *chestIt;
    bool result = false;
    withPlayer(playerId, [&](Player& player) {
        if (deposit) {
            const auto stack = player.getInventorySlot(playerSlot);
            if (!stack.has_value() || stack->quantity < quantity) {
                return;
            }
            ItemStack moved = *stack;
            moved.quantity = quantity;
            if (!chest.addItem(moved)) {
                return;
            }
            result = player.removeItem(playerSlot, quantity);
            return;
        }

        const auto stack = chest.getSlot(chestSlot);
        if (!stack.has_value() || stack->quantity < quantity) {
            return;
        }
        ItemStack moved = *stack;
        moved.quantity = quantity;
        if (!player.addItem(moved)) {
            return;
        }
        result = chest.removeItem(chestSlot, quantity);
    });
    return result;
}

bool GameWorld::placeDecoration(uint16_t playerId, uint8_t slot, const Position& position) {
    bool result = false;
    withPlayer(playerId, [&](Player& player) {
        const auto stack = player.getInventorySlot(slot);
        if (!stack.has_value()) {
            return;
        }
        const auto* definition =
                ItemCatalog::getInstance().getDefinition(static_cast<ItemId>(stack->item.id));
        if (definition == nullptr || definition->type != ItemType::DECORATION) {
            return;
        }

        decorations.push_back(PlacedDecoration{nextDecorationId++, stack->item.id, position});
        result = player.removeItem(slot, 1);
    });
    return result;
}

void GameWorld::applyCheat(uint16_t playerId, CheatCode code, uint8_t bundle, int32_t amount) {
    withPlayer(playerId, [&](Player& player) {
        switch (code) {
            case CheatCode::SET_HEALTH:
                player.setHealth(
                        std::clamp(static_cast<float>(amount), 0.0F, player.getMaxHealth()));
                break;
            case CheatCode::SET_ENERGY:
                player.setEnergy(
                        std::clamp(static_cast<float>(amount), 0.0F, player.getMaxEnergy()));
                break;
            case CheatCode::ADD_GOLD:
                if (amount >= 0) {
                    player.addGoldenCoins(static_cast<uint32_t>(amount));
                } else {
                    player.deductGoldenCoins(static_cast<uint32_t>(-static_cast<int64_t>(amount)));
                }
                break;
            case CheatCode::COMPLETE_BUNDLE:
                if (bundle < BUNDLE_COUNT) {
                    const BundleId id = static_cast<BundleId>(bundle);
                    handleBundleEvent(id, getCommunityCenter().forceCompleteBundle(id));
                }
                break;
            case CheatCode::COMPLETE_ALL_BUNDLES:
                for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
                    const BundleId id = static_cast<BundleId>(i);
                    handleBundleEvent(id, getCommunityCenter().forceCompleteBundle(id));
                }
                break;
            case CheatCode::NEXT_DUNGEON_LEVEL: {
                const MapPosition& current = player.getMapPosition();
                if (current.zone != MapZone::DUNGEON || current.dungeonLevel >= DUNGEON_MAX_LEVEL) {
                    break;
                }
                changePlayerZone(playerId,
                                 MapPosition{current.position, MapZone::DUNGEON,
                                             static_cast<uint8_t>(current.dungeonLevel + 1)});
                break;
            }
            case CheatCode::CARE_ALL_CROPS:
                farm.careAllCrops();
                break;
            case CheatCode::CARE_ALL_ANIMALS:
                farm.careAllAnimals();
                break;
        }
    });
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
                            .chests = chests,
                            .decorations = decorations};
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

SaveData GameWorld::captureState() const {
    SaveData save;
    save.game.gameName = gameInfo.gameName;
    save.game.ownerName = gameInfo.ownerName;
    save.game.mode = static_cast<uint8_t>(mode);
    save.game.maxPlayers =
            gameInfo.maxPlayers == 0 ?
                    static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255)) :
                    gameInfo.maxPlayers;
    save.game.mapId = gameInfo.mapId;
    save.clock = ClockSave{clock.getCurrentDay(), clock.getDayTimeSeconds()};

    for (const auto& [id, player]: playerService.getPlayers()) {
        save.players.push_back(player.toSave());
    }
    std::sort(save.players.begin(), save.players.end(),
              [](const PlayerSave& a, const PlayerSave& b) { return a.name < b.name; });

    save.farm = farm.toSave();
    save.community = getCommunityCenter().toSave();
    save.community.marketRewardPending = communityCenterService.isMarketRewardPending();
    save.community.marketRewardActive = communityCenterService.isMarketRewardActive();
    save.community.marketRewardDay = communityCenterService.getMarketRewardDay();
    for (const GroundItem& ground: groundItems.getItems()) {
        save.groundItems.push_back(GroundItemSave{
                ItemConversion::toSave(ground.stack), static_cast<uint8_t>(ground.position.zone),
                ground.position.dungeonLevel, ground.position.position.x,
                ground.position.position.y});
    }
    for (const Chest& chest: chests) {
        save.placedObjects.push_back(
                PlacedObjectSave{chest.getId(), static_cast<uint16_t>(ItemId::CHEST),
                                 chest.getPosition().x, chest.getPosition().y});
    }
    for (const PlacedDecoration& decoration: decorations) {
        save.placedObjects.push_back(PlacedObjectSave{
                decoration.id, decoration.itemId, decoration.position.x, decoration.position.y});
    }
    return save;
}

void GameWorld::restoreState(const SaveData& save) {
    if (!playerService.getPlayers().empty()) {
        throw std::logic_error("restoreState requiere un mundo sin jugadores");
    }
    if (save.game.mode > static_cast<uint8_t>(GameMode::MULTIPLAYER)) {
        throw SaveError("Guardado inválido: modo de juego desconocido");
    }

    std::vector<GroundItem> restoredGround;
    for (const GroundItemSave& ground: save.groundItems) {
        if (ground.zone > static_cast<uint8_t>(MapZone::CABIN)) {
            throw SaveError("Guardado inválido: ítem del suelo en una zona desconocida");
        }
        restoredGround.push_back(
                GroundItem{ItemConversion::fromSave(ground.item),
                           MapPosition{Position{ground.x, ground.y},
                                       static_cast<MapZone>(ground.zone), ground.dungeonLevel}});
    }

    farm.restore(save.farm);
    getCommunityCenter().restore(save.community);

    chests.clear();
    decorations.clear();
    nextChestId = 1;
    nextDecorationId = 1;
    for (const PlacedObjectSave& object: save.placedObjects) {
        if (object.id == 0 || object.itemId == 0) {
            throw SaveError("Guardado inválido: objeto colocado sin id o ítem");
        }
        if (object.itemId == static_cast<uint16_t>(ItemId::CHEST)) {
            chests.emplace_back(object.id, Position{object.x, object.y});
            nextChestId = std::max(nextChestId, static_cast<uint16_t>(object.id + 1u));
        } else {
            decorations.push_back(
                    PlacedDecoration{object.id, object.itemId, Position{object.x, object.y}});
            nextDecorationId = std::max(nextDecorationId, static_cast<uint16_t>(object.id + 1u));
        }
    }

    // IDs provisorios desde arriba del rango: los IDs de cliente crecen desde 1, así que no chocan.
    uint16_t placeholderId = std::numeric_limits<uint16_t>::max();
    const bool repeatedPlayer = std::any_of(
            save.players.begin(), save.players.end(), [&](const PlayerSave& playerSave) {
                return playerService.findPlayerByName(playerSave.name).has_value() ||
                       !playerService.restorePlayer(placeholderId--, playerSave);
            });
    if (repeatedPlayer) {
        throw SaveError("Guardado inválido: jugador repetido");
    }

    groundItems.restore(std::move(restoredGround));
    clock.restore(save.clock.day, save.clock.dayTimeSeconds);
    npcInteractions.setDay(clock.getCurrentDay());
    communityCenterService.restoreMarketRewardState(
            save.community.marketRewardPending, save.community.marketRewardActive,
            save.community.marketRewardDay, clock.getCurrentDay());

    gameInfo.gameName = save.game.gameName;
    gameInfo.ownerName = save.game.ownerName;
    // El máximo nunca puede superar el del servidor, aunque el archivo diga otra cosa.
    const auto serverLimit = static_cast<uint8_t>(
            std::min<std::uint16_t>(config.game.max_players, std::numeric_limits<uint8_t>::max()));
    gameInfo.maxPlayers =
            std::clamp<uint8_t>(save.game.maxPlayers, 1, std::max<uint8_t>(serverLimit, 1));
    gameInfo.mapId = save.game.mapId;
    mode = static_cast<GameMode>(save.game.mode);
    // Una partida cuyo centro comunitario está completo ya terminó: no se reactiva al cargarla.
    state = getCommunityCenter().allCompleted() ? GameState::FINISHED : GameState::PAUSED;
}
