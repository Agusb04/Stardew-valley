#include "server/model/gameWorld.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/AnimalType.h"
#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/EntityType.h"
#include "common/constants/model/PlayerState.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/TileGrid.h"
#include "common/items/ItemId.h"
#include "server/model/entities/orc.h"
#include "server/model/entities/vampire.h"
#include "server/model/items/itemFactory.h"

namespace {

// Radio alrededor de PLAYER_BED dentro del cual se considera que el jugador durmió en la cama.
constexpr float BED_INTERACTION_RADIUS = 5.0f;
constexpr float ATTACK_RADIUS = 2.0f;
constexpr float ENEMY_ATTACK_RANGE = 1.5f;
constexpr float GIFT_INTERACTION_RADIUS = 3.0f;
constexpr float COMMUNITY_CENTER_INTERACTION_RADIUS = 5.0f;
// Los mensajes de los NPC viajan por el mismo canal de chat privado.
constexpr uint16_t NPC_SENDER_ID = 0;
constexpr const char* SYSTEM_SENDER_NAME = "Sistema";
constexpr const char* COMMUNITY_CENTER_SENDER_NAME = "Centro comunitario";
constexpr uint8_t CROP_SEED_REWARD_QUANTITY = 5;
constexpr uint32_t METALS_REWARD_GOLD = 500;
constexpr float COMBAT_REWARD_VITAL_BUFF = 0.25f;
constexpr float MARKET_REWARD_BUY_MULTIPLIER = 0.5f;
constexpr float MARKET_REWARD_SELL_MULTIPLIER = 2.0f;
constexpr float DEFAULT_PRICE_MULTIPLIER = 1.0f;
constexpr float ANIMAL_REWARD_SPACING = 5.0f;
constexpr float ANIMAL_REWARD_Y_OFFSET = 5.0f;
constexpr uint32_t COW_FALLBACK_BUY_PRICE = 80;
constexpr uint32_t CHICKEN_FALLBACK_BUY_PRICE = 20;
constexpr AnimalType ANIMAL_REWARD_ENTRIES[] = {AnimalType::COW, AnimalType::CHICKEN,
                                                AnimalType::CHICKEN};

std::string bundleName(BundleId id) {
    switch (id) {
        case BundleId::CROPS:
            return "Cultivos";
        case BundleId::METALS:
            return "Metales";
        case BundleId::ANIMAL_PRODUCTS:
            return "Productos animales";
        case BundleId::COMBAT:
            return "Pelea";
        case BundleId::MONEY:
            return "Dinero";
    }
    return "Desconocido";
}

uint32_t configBuyPrice(const GameConfig& config, const std::string& key, uint32_t fallback) {
    const auto price = config.prices.find(key);
    if (price == config.prices.end() || !price->second.buy_price.has_value()) {
        return fallback;
    }
    return *price->second.buy_price;
}

float distanceBetween(const Position& a, const Position& b) {
    return std::hypot(a.x - b.x, a.y - b.y);
}

RockNode* rockAtTile(DungeonLevel& level, const Position& tilePosition) {
    auto& rocks = level.getRocks();

    const auto rock =
            std::find_if(rocks.begin(), rocks.end(), [&tilePosition](const RockNode& candidate) {
                return !candidate.getIsMined() &&
                       TileGrid::sameTile(candidate.getPosition(), tilePosition);
            });

    return rock == rocks.end() ? nullptr : &(*rock);
}

MapPosition interactionTarget(const Player& player) {
    const MapPosition current = player.getMapPosition();
    return {TileGrid::adjacent(current.position, player.getFacingDirection()), current.zone,
            current.dungeonLevel};
}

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

bool matchesDirection(const Position& origin, const Position& target, Direction direction) {
    switch (direction) {
        case Direction::UP:
            return target.y <= origin.y;
        case Direction::DOWN:
            return target.y >= origin.y;
        case Direction::LEFT:
            return target.x <= origin.x;
        case Direction::RIGHT:
            return target.x >= origin.x;
        default:
            return false;
    }
}

Enemy* nearestEnemy(DungeonLevel& level, const Position& origin, Direction direction) {
    Enemy* nearest = nullptr;
    float nearestDistance = ATTACK_RADIUS;

    for (auto& enemy: level.getEnemies()) {
        if (enemy->getIsDead() || enemy->getIsImmortal() ||
            !matchesDirection(origin, enemy->getPosition(), direction)) {
            continue;
        }
        const float distance = distanceBetween(enemy->getPosition(), origin);
        if (distance <= nearestDistance) {
            nearest = enemy.get();
            nearestDistance = distance;
        }
    }
    return nearest;
}

GameInfo makeDefaultGameInfo(const GameConfig& config) {
    GameInfo info;
    info.maxPlayers = static_cast<uint8_t>(std::min<std::uint16_t>(config.game.max_players, 255));
    info.mapId = "default";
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
        npcInteractions(config),
        dayDurationSeconds(config.game.day_duration_seconds()) {}

bool GameWorld::addPlayer(uint16_t id, const std::string& name,
                          const CharacterAppearance& appearance) {
    const std::size_t maxPlayers =
            gameInfo.maxPlayers == 0 ? config.game.max_players : gameInfo.maxPlayers;
    if (players.size() >= maxPlayers)
        return false;

    std::uniform_int_distribution<uint32_t> goldDist(config.player.initial_gold_min,
                                                     config.player.initial_gold_max);
    const uint32_t initialGold = goldDist(rng);

    const MapPosition spawn = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    const auto [playerIt, inserted] = players.try_emplace(id, id, name, spawn.position, initialGold,
                                                          config.player, appearance);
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
    moveBudgetSeconds.erase(id);
    connectedPlayers.erase(id);
    gameMap.removePlayer(id);
    npcInteractions.closeChat(id);
}

void GameWorld::disconnectPlayer(uint16_t id) {
    connectedPlayers.erase(id);
    npcInteractions.closeChat(id);
}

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
    moveBudgetSeconds.erase(oldId);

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
    const auto player = std::find_if(players.cbegin(), players.cend(), [&name](const auto& entry) {
        return entry.second.getName() == name;
    });
    if (player == players.cend()) {
        return std::nullopt;
    }
    return player->first;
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

    faceMovement(*player, dx, dy);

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

bool GameWorld::movePlayerByCommand(uint16_t id, float dx, float dy) {
    // Un jugador que todavía no tiene crédito arranca con el tope, así su primer paso no se pierde.
    float& budget =
            moveBudgetSeconds.try_emplace(id, MovementLimits::BUDGET_CAP_SECONDS).first->second;
    if (budget < MovementLimits::COMMAND_STEP_SECONDS) {
        return false;
    }
    budget -= MovementLimits::COMMAND_STEP_SECONDS;
    return movePlayer(id, dx, dy, MovementLimits::COMMAND_STEP_SECONDS);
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
        handleBundleEvent(BundleId::COMBAT, communityCenter.leaveDungeonLevel(id));
    }

    player->setMapPosition(destination);
    gameMap.updatePlayerPosition(id, destination);

    if (entersDungeon && (!wasInDungeon || destination.dungeonLevel != previous.dungeonLevel)) {
        communityCenter.enterDungeonLevel(id, destination.dungeonLevel,
                                          levelHasSkull(destination.dungeonLevel));
    }
    return true;
}

bool GameWorld::plantCrop(uint16_t playerId, CropSpecies species) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() ||
        player->getMapPosition().zone != MapZone::FARM) {
        return false;
    }

    const auto seed = ItemFactory::createSeed(species);
    if (!seed.has_value() || !player->hasItemQuantity(seed->item.id, 1)) {
        return false;
    }

    // Se descuenta la semilla antes de plantar para no dar cultivos gratis si
    // el tile no esta arado u ocupado. Si falla, se devuelve.
    if (!player->removeItemById(seed->item.id, 1)) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    if (!GameMap::isPositionWalkable(target) ||
        !farm.plant(target.position.x, target.position.y, species)) {
        player->addItem(*seed);
        return false;
    }

    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

bool GameWorld::useTool(uint16_t playerId, Tools tool) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }

    const MapPosition mapPosition = player->getMapPosition();
    const MapPosition target = interactionTarget(*player);

    switch (tool) {
        case Tools::SHOVEL: {
            if (mapPosition.zone != MapZone::FARM || !GameMap::isPositionWalkable(target) ||
                !farm.till(target.position.x, target.position.y)) {
                return false;
            }
            player->consumeEnergy(config.player.action_energy_cost);
            return true;
        }
        case Tools::WATERING_CAN: {
            if (mapPosition.zone != MapZone::FARM || !GameMap::isPositionWalkable(target) ||
                !farm.water(target.position.x, target.position.y)) {
                return false;
            }
            player->consumeEnergy(config.player.action_energy_cost);
            return true;
        }
        case Tools::PICKAXE: {
            if (mapPosition.zone != MapZone::DUNGEON ||
                mapPosition.dungeonLevel < DUNGEON_MIN_LEVEL ||
                mapPosition.dungeonLevel > DUNGEON_MAX_LEVEL) {
                return false;
            }

            if (!GameMap::isPositionWalkable(target)) {
                return false;
            }

            RockNode* rock =
                    rockAtTile(dungeon.getLevel(mapPosition.dungeonLevel), target.position);
            if (rock == nullptr) {
                return false;
            }

            const MiningResult result = rock->hit(player->getEffectivenessMultiplier(), rng);
            player->consumeEnergy(config.player.action_energy_cost);

            if (result.triggeredOrcHorde) {
                dungeon.getLevel(mapPosition.dungeonLevel).spawnOrcHorde(rock->getPosition());
            }

            // Un golpe válido cuenta como acción aunque todavía no rompa la roca
            // o el mineral se destruya. Solo se crea un ítem al obtenerlo.
            if (!result.success) {
                return true;
            }

            const auto stack = ItemFactory::createFromMining(result);
            if (!stack.has_value()) {
                return true;
            }

            if (!player->addItem(*stack)) {
                dropItem(*stack, MapPosition{rock->getPosition(), mapPosition.zone,
                                             mapPosition.dungeonLevel});
            }
            return true;
        }
        default:
            return false;
    }
}

bool GameWorld::harvestCrop(uint16_t playerId) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() ||
        player->getMapPosition().zone != MapZone::FARM) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    if (!GameMap::isPositionWalkable(target)) {
        return false;
    }

    const auto harvest = farm.harvest(target.position.x, target.position.y);
    if (!harvest.has_value()) {
        return false;
    }

    const auto stack = ItemFactory::createFromHarvest(*harvest);
    if (!stack.has_value()) {
        return false;
    }

    if (!player->addItem(*stack)) {
        dropItem(*stack, target);
    }
    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

bool GameWorld::collectAnimalProduct(uint16_t playerId) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious() ||
        player->getMapPosition().zone != MapZone::FARM) {
        return false;
    }

    const MapPosition target = interactionTarget(*player);
    if (!GameMap::isPositionWalkable(target)) {
        return false;
    }

    std::optional<AnimalProduct> product = farm.collectAnimalProductAt(target.position);
    if (!product.has_value()) {
        product = farm.pickUpDroppedProductAt(target.position);
    }
    if (!product.has_value()) {
        return false;
    }

    const auto stack = ItemFactory::createFromAnimal(*product);
    if (!stack.has_value()) {
        return false;
    }

    if (!player->addItem(*stack)) {
        dropItem(*stack, MapPosition{product->position, MapZone::FARM, 0});
    }
    player->consumeEnergy(config.player.action_energy_cost);
    return true;
}

bool GameWorld::attack(uint16_t playerId, Direction direction) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || player->getIsUnconscious()) {
        return false;
    }

    player->setFacingDirection(direction);

    const MapPosition mapPosition = player->getMapPosition();
    if (mapPosition.zone != MapZone::DUNGEON || mapPosition.dungeonLevel < DUNGEON_MIN_LEVEL ||
        mapPosition.dungeonLevel > DUNGEON_MAX_LEVEL) {
        return false;
    }

    Enemy* target = nearestEnemy(dungeon.getLevel(mapPosition.dungeonLevel), mapPosition.position,
                                 direction);
    if (target == nullptr) {
        return false;
    }

    player->consumeEnergy(config.player.action_energy_cost);
    target->takeDamage(player->getWeaponDamage() * player->getEffectivenessMultiplier());

    if (target->getIsDead()) {
        player->addGoldenCoins(target->calculateGoldDrop());
        if (target->shouldDropSilver()) {
            const auto silver =
                    ItemFactory::createFromCatalog(static_cast<uint16_t>(ItemId::SILVER));
            if (silver.has_value()) {
                const ItemStack stack{*silver, 1};
                if (!player->addItem(stack)) {
                    dropItem(stack, MapPosition{target->getPosition(), mapPosition.zone,
                                                mapPosition.dungeonLevel});
                }
            }
        }
        handleBundleEvent(BundleId::COMBAT, registerEnemyDefeat(*target, mapPosition.dungeonLevel));
    }

    return true;
}

bool GameWorld::interactWithNpc(uint16_t playerId, PointOfInterest poi) {
    const Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId)) {
        return false;
    }

    if (poi == PointOfInterest::COMMUNITY_CENTER_ENTRANCE) {
        if (!isNearCommunityCenter(*player)) {
            notifyCommunityCenter(playerId, "Estás demasiado lejos del centro comunitario.");
            return false;
        }
        notifyCommunityCenter(playerId, communityCenterStatus());
        return true;
    }

    const NpcInteractionResult result = npcInteractions.interact(playerId, *player, gameMap, poi);
    const std::string senderName = result.npcName.empty() ? SYSTEM_SENDER_NAME : result.npcName;
    chat.addPrivate(NPC_SENDER_ID, senderName, playerId, result.message);
    return result.succeeded();
}

bool GameWorld::sendNpcChat(uint16_t playerId, const std::string& text) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId)) {
        return false;
    }

    const NpcInteractionResult result =
            npcInteractions.handleCommand(playerId, *player, gameMap, text);
    const std::string senderName = result.npcName.empty() ? SYSTEM_SENDER_NAME : result.npcName;
    chat.addPrivate(NPC_SENDER_ID, senderName, playerId, result.message);
    return result.succeeded();
}

void GameWorld::closeNpcChat(uint16_t playerId) { npcInteractions.closeChat(playerId); }

bool GameWorld::isNearCommunityCenter(const Player& player) const {
    const MapPosition position = player.getMapPosition();
    if (position.zone != MapZone::COMMUNITY_CENTER) {
        return false;
    }
    return GameMap::isInInteractionRange(
            position, gameMap.getPoiPosition(PointOfInterest::COMMUNITY_CENTER_ENTRANCE),
            COMMUNITY_CENTER_INTERACTION_RADIUS);
}

void GameWorld::notifyCommunityCenter(uint16_t playerId, const std::string& message) {
    chat.addPrivate(NPC_SENDER_ID, COMMUNITY_CENTER_SENDER_NAME, playerId, message);
}

void GameWorld::notifyCommunityCenterToAll(const std::string& message) {
    for (const auto& [id, player]: players) {
        chat.addPrivate(NPC_SENDER_ID, COMMUNITY_CENTER_SENDER_NAME, id, message);
    }
}

std::string GameWorld::communityCenterStatus() const {
    std::string message = "Centro comunitario:";
    for (uint8_t i = 0; i < BUNDLE_COUNT; ++i) {
        const BundleId id = static_cast<BundleId>(i);
        const BundleState& bundleState = communityCenter.getBundle(id);
        message += "\n- " + bundleName(id) + ": " + std::to_string(bundleState.progress) + "/" +
                   std::to_string(bundleState.required);
        if (bundleState.completed) {
            message += " (completo)";
        }
    }
    return message;
}

bool GameWorld::donateBundleItem(uint16_t playerId, BundleId bundle, uint8_t slot,
                                 uint8_t quantity) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId) || quantity == 0 ||
        static_cast<uint8_t>(bundle) >= BUNDLE_COUNT) {
        return false;
    }
    if (!isNearCommunityCenter(*player)) {
        notifyCommunityCenter(playerId, "Estás demasiado lejos del centro comunitario.");
        return false;
    }

    const auto stack = player->getInventorySlot(slot);
    if (!stack.has_value() || stack->item.isTool) {
        return false;
    }

    const ItemId itemId = static_cast<ItemId>(stack->item.id);
    const uint8_t available = std::min(quantity, stack->quantity);
    const uint8_t accepted =
            communityCenter.acceptedItemQuantity(bundle, itemId, stack->item.quality, available);
    if (accepted == 0) {
        notifyCommunityCenter(playerId, "Ese ítem no pertenece al set seleccionado.");
        return false;
    }
    if (!player->removeItem(slot, accepted)) {
        return false;
    }

    const BundleDonation donation =
            communityCenter.donateItem(bundle, itemId, stack->item.quality, accepted);
    if (!donation.accepted) {
        return false;
    }

    notifyCommunityCenter(playerId, "Donaste " + std::to_string(donation.consumed) + " " +
                                            stack->item.name + ".");
    handleBundleEvent(bundle, donation.event);
    return true;
}

bool GameWorld::donateMoney(uint16_t playerId, uint32_t amount) {
    Player* player = getPlayer(playerId);
    if (player == nullptr || !isPlayerConnected(playerId) || amount == 0) {
        return false;
    }
    if (!isNearCommunityCenter(*player)) {
        notifyCommunityCenter(playerId, "Estás demasiado lejos del centro comunitario.");
        return false;
    }

    const uint32_t toDonate = std::min(amount, communityCenter.remainingMoney());
    if (toDonate == 0 || player->getGoldenCoins() < toDonate) {
        return false;
    }
    if (!player->deductGoldenCoins(toDonate)) {
        return false;
    }

    const MoneyDonation donation = communityCenter.donateMoney(toDonate);
    if (!donation.accepted) {
        return false;
    }

    notifyCommunityCenter(playerId, "Donaste " + std::to_string(donation.consumed) + " monedas.");
    handleBundleEvent(BundleId::MONEY, donation.event);
    return true;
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
    const Player* sender = getPlayer(senderId);
    if (sender == nullptr || !isPlayerConnected(senderId)) {
        return false;
    }

    // Mientras haya una conversación abierta, los comandos con "/" van al comerciante.
    if (npcInteractions.hasActiveChat(senderId) && !text.empty() && text.front() == '/') {
        return sendNpcChat(senderId, text);
    }

    const auto parsed = ChatService::parse(text);
    if (!parsed.has_value()) {
        return false;
    }

    if (!parsed->isPrivate) {
        return chat.addBroadcast(senderId, sender->getName(), parsed->body);
    }

    const auto recipientId = findPlayerByName(parsed->target);
    if (!recipientId.has_value() || !isPlayerConnected(*recipientId)) {
        return false;
    }

    return chat.addPrivate(senderId, sender->getName(), *recipientId, parsed->body);
}

bool GameWorld::sendBroadcastChat(uint16_t senderId, const std::string& text) {
    const Player* sender = getPlayer(senderId);
    if (sender == nullptr || !isPlayerConnected(senderId)) {
        return false;
    }
    return chat.addBroadcast(senderId, sender->getName(), text);
}

bool GameWorld::sendPrivateChat(uint16_t senderId, const std::string& recipientName,
                                const std::string& text) {
    const Player* sender = getPlayer(senderId);
    if (sender == nullptr || !isPlayerConnected(senderId)) {
        return false;
    }

    const auto recipientId = findPlayerByName(recipientName);
    if (!recipientId.has_value() || !isPlayerConnected(*recipientId)) {
        return false;
    }

    return chat.addPrivate(senderId, sender->getName(), *recipientId, text);
}

bool GameWorld::offerGift(uint16_t senderId, uint16_t recipientId, uint8_t slot, uint8_t quantity) {
    Player* sender = getPlayer(senderId);
    if (sender == nullptr || !isPlayerConnected(senderId)) {
        return false;
    }

    const auto stack = sender->getInventorySlot(slot);
    std::optional<ItemStack> requestedStack;
    const ItemStack* stackPtr = nullptr;
    if (stack.has_value()) {
        stackPtr = &*stack;
        if (quantity > 0 && quantity <= stack->quantity) {
            requestedStack = ItemStack{stack->item, quantity};
            stackPtr = &*requestedStack;
        }
    }

    const Player* recipient = getPlayer(recipientId);
    if (recipient == nullptr || !isPlayerConnected(recipientId)) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr,
                                  GiftOfferError::PLAYER_UNAVAILABLE);
        return false;
    }

    if (senderId == recipientId) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr, GiftOfferError::SELF_GIFT);
        return false;
    }

    if (!GameMap::isInInteractionRange(sender->getMapPosition(), recipient->getMapPosition(),
                                       GIFT_INTERACTION_RADIUS)) {
        gifts.enqueueOfferFailure(senderId, recipientId, stackPtr, GiftOfferError::OUT_OF_RANGE);
        return false;
    }

    const bool offered = gifts.offer(*sender, *recipient, slot, quantity);
    drainOrphanedGiftItems();
    return offered;
}

bool GameWorld::respondToGift(uint16_t recipientId, uint32_t giftId, bool accept) {
    Player* recipient = getPlayer(recipientId);
    if (recipient == nullptr || !isPlayerConnected(recipientId)) {
        return false;
    }

    const auto senderId = gifts.senderOf(giftId);
    if (!senderId.has_value() || !isPlayerConnected(*senderId)) {
        return false;
    }

    Player* sender = getPlayer(*senderId);
    if (sender == nullptr) {
        return false;
    }

    const bool responded = gifts.respond(*recipient, *sender, giftId, accept);
    drainOrphanedGiftItems();
    return responded;
}

void GameWorld::cancelGiftsFor(uint16_t playerId) {
    gifts.cancelFor(playerId, [this](uint16_t id) { return getPlayer(id); });
    drainOrphanedGiftItems();
}

std::vector<PendingChat> GameWorld::takePendingChats() { return chat.takePending(); }

std::vector<PendingGiftOffer> GameWorld::takePendingGiftOffers() {
    return gifts.takePendingOffers();
}

std::vector<PendingGiftResult> GameWorld::takePendingGiftResults() {
    return gifts.takePendingResults();
}

void GameWorld::drainOrphanedGiftItems() {
    for (const auto& orphan: gifts.takeOrphanedItems()) {
        const Player* player = getPlayer(orphan.playerId);
        if (player != nullptr) {
            dropItem(orphan.stack, player->getMapPosition());
        } else {
            dropItem(orphan.stack, gameMap.getPoiPosition(PointOfInterest::PLAYER_BED));
        }
    }
}

void GameWorld::dropItem(const ItemStack& stack, const MapPosition& position) {
    uint8_t remaining = stack.quantity;

    // Se apila con lo que ya haya en el suelo en la misma posición.
    for (auto& ground: groundItems) {
        if (remaining == 0) {
            return;
        }
        if (!(ground.position == position) || ground.stack.item.id != stack.item.id ||
            ground.stack.item.quality != stack.item.quality) {
            continue;
        }
        const uint8_t space = static_cast<uint8_t>(ItemStack::MAX_STACK - ground.stack.quantity);
        const uint8_t toAdd = std::min(remaining, space);
        ground.stack.quantity += toAdd;
        remaining -= toAdd;
    }

    while (remaining > 0) {
        ItemStack dropped = stack;
        dropped.quantity = std::min(remaining, ItemStack::MAX_STACK);
        groundItems.push_back(GroundItem{dropped, position});
        remaining -= dropped.quantity;
    }
}

bool GameWorld::checkAllPlayersReady() const {
    bool hasConnectedPlayer = false;

    for (const auto& [id, player]: players) {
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
    currentDay++;
    currentDayTimeSeconds = 0.0f;

    npcInteractions.setDay(currentDay);
    if (marketRewardPending) {
        marketRewardPending = false;
        marketRewardActive = true;
        marketRewardDay = currentDay;
    } else if (marketRewardActive && currentDay != marketRewardDay) {
        marketRewardActive = false;
    }
    updateMarketModifiers();

    farm.advanceDay();
    dungeon.resetSpawns();

    for (auto& [id, player]: players) {
        if (player.getMapPosition().zone == MapZone::DUNGEON) {
            handleBundleEvent(BundleId::COMBAT, communityCenter.leaveDungeonLevel(id));
        }
    }

    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    for (auto& [id, player]: players) {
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
    if (players.empty()) {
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

    currentDayTimeSeconds += deltaTime;

    for (auto& entry: moveBudgetSeconds) {
        entry.second = std::min(MovementLimits::BUDGET_CAP_SECONDS, entry.second + deltaTime);
    }

    farm.updateTick(deltaTime);
    dungeon.updateTick(deltaTime);
    updateEnemyCombat(deltaTime);

    for (const auto& [id, player]: players) {
        gameMap.updatePlayerPosition(id, player.getMapPosition());
    }

    // Verificar si se alcanzo el limite configurado del dia o si todos estan listos.
    // El avance se completa en el siguiente tick para que el cliente reciba el estado de cierre.
    if (currentDayTimeSeconds >= dayDurationSeconds || checkAllPlayersReady()) {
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
            for (auto& [id, player]: players) {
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
                    communityCenter.registerPlayerDamage(target->getId());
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

BundleEvent GameWorld::registerEnemyDefeat(const Enemy& enemy, uint8_t dungeonLevel) {
    switch (enemy.getType()) {
        case EnemyType::SKELETON:
            return communityCenter.registerSkeletonKill(dungeonLevel);
        case EnemyType::ORC:
            return communityCenter.registerOrcKill(static_cast<const Orc&>(enemy).getHordeId());
        case EnemyType::VAMPIRE_MALE:
        case EnemyType::VAMPIRE_FEMALE: {
            const auto& vampire = static_cast<const Vampire&>(enemy);
            return communityCenter.registerVampireKill(dungeonLevel, enemy.getId(),
                                                       vampire.getPartnerId(), enemy.getType());
        }
        default:
            return BundleEvent{};
    }
}

void GameWorld::handleBundleEvent(BundleId id, const BundleEvent& event) {
    if (!event.completedBundle) {
        return;
    }
    applyBundleReward(id);
    notifyCommunityCenterToAll("¡Se completó el set de " + bundleName(id) + "!");
    if (event.allCompleted) {
        finish();
    }
}

void GameWorld::giveItemToAll(const ItemStack& stack) {
    for (auto& [id, player]: players) {
        if (!player.addItem(stack)) {
            dropItem(stack, player.getMapPosition());
        }
    }
}

void GameWorld::giveGoldToAll(uint32_t amount) {
    for (auto& [id, player]: players) {
        player.addGoldenCoins(amount);
    }
}

void GameWorld::giveAnimalReward() {
    const MapPosition bed = gameMap.getPoiPosition(PointOfInterest::PLAYER_BED);
    uint8_t index = 0;
    for (const AnimalType type: ANIMAL_REWARD_ENTRIES) {
        const Position position{bed.position.x + static_cast<float>(index) * ANIMAL_REWARD_SPACING,
                                bed.position.y + ANIMAL_REWARD_Y_OFFSET};
        ++index;
        if (farm.addAnimal(type, position)) {
            continue;
        }
        const std::string priceKey = type == AnimalType::COW ? "cow" : "chicken";
        const uint32_t fallback =
                type == AnimalType::COW ? COW_FALLBACK_BUY_PRICE : CHICKEN_FALLBACK_BUY_PRICE;
        giveGoldToAll(configBuyPrice(config, priceKey, fallback));
    }
}

void GameWorld::applyBundleReward(BundleId id) {
    switch (id) {
        case BundleId::CROPS: {
            const ItemId seeds[] = {ItemId::STRAWBERRY_SEED, ItemId::GREEN_ONION_SEED,
                                    ItemId::POTATO_SEED, ItemId::PUMPKIN_SEED};
            for (const ItemId seedId: seeds) {
                const auto seed = ItemFactory::createFromCatalog(static_cast<uint16_t>(seedId));
                if (seed.has_value()) {
                    giveItemToAll(ItemStack{*seed, CROP_SEED_REWARD_QUANTITY});
                }
            }
            return;
        }
        case BundleId::METALS:
            giveGoldToAll(METALS_REWARD_GOLD);
            return;
        case BundleId::ANIMAL_PRODUCTS:
            giveAnimalReward();
            return;
        case BundleId::COMBAT:
            for (auto& [playerId, player]: players) {
                player.applyPermanentVitalBuff(COMBAT_REWARD_VITAL_BUFF);
            }
            return;
        case BundleId::MONEY:
            marketRewardPending = true;
            return;
    }
}

void GameWorld::updateMarketModifiers() {
    const float buyMultiplier =
            marketRewardActive ? MARKET_REWARD_BUY_MULTIPLIER : DEFAULT_PRICE_MULTIPLIER;
    const float sellMultiplier =
            marketRewardActive ? MARKET_REWARD_SELL_MULTIPLIER : DEFAULT_PRICE_MULTIPLIER;
    npcInteractions.setMarketModifiers(buyMultiplier, sellMultiplier);
}

void GameWorld::collectFarmNotifications() {
    for (const Notification& notification: farm.takeNotifications()) {
        queueNotification(notification);
    }
}

void GameWorld::queueNotification(const Notification& notification) {
    pendingNotifications.push_back(notification);
}

std::vector<Notification> GameWorld::takeNotifications() {
    std::vector<Notification> notifications;
    notifications.swap(pendingNotifications);
    return notifications;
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
    snapshot.mapId = gameInfo.mapId;
    snapshot.isDayEnding = state == GameState::DAY_ENDING;
    snapshot.isGameWon = state == GameState::FINISHED;
    snapshot.communityCenter = communityCenter.toDTO();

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
        dto.direction = static_cast<uint8_t>(player.getFacingDirection());
        dto.state = static_cast<uint8_t>(playerStateOf(player));
        dto.hp = toU16(player.getHealth());
        dto.maxHp = toU16(player.getMaxHealth());
        dto.energy = toU16(player.getEnergy());
        dto.maxEnergy = toU16(player.getMaxEnergy());
        dto.gold = player.getGoldenCoins();
        dto.selectedSlot = player.getSelectedSlot();
        dto.appearance = player.getAppearance();
        dto.zone = static_cast<uint8_t>(player.getMapPosition().zone);
        dto.dungeonLevel = player.getMapPosition().dungeonLevel;

        if (!viewerId.has_value() || *viewerId == id) {
            for (uint8_t slot = 0; slot < INVENTORY_CAPACITY; slot++) {
                const auto stack = player.getInventorySlot(slot);
                if (!stack.has_value()) {
                    continue;
                }
                dto.inventory.push_back(ItemDTO{stack->item.id, stack->quantity,
                                                static_cast<uint8_t>(stack->item.quality)});
            }
        }

        snapshot.players.push_back(std::move(dto));
    }

    const auto appendGroundItem = [&snapshot](const ItemStack& stack, const MapPosition& where) {
        GroundItemDTO dto;
        dto.item = ItemDTO{stack.item.id, stack.quantity, static_cast<uint8_t>(stack.item.quality)};
        dto.x = toU16(where.position.x);
        dto.y = toU16(where.position.y);
        dto.zone = static_cast<uint8_t>(where.zone);
        dto.dungeonLevel = where.dungeonLevel;
        snapshot.items.push_back(std::move(dto));
    };

    for (const auto& [key, tile]: farm.getTiles()) {
        (void)key;
        const Crop* crop = tile.getCrop();
        if (crop == nullptr) {
            continue;
        }
        EntityDTO dto;
        dto.id = crop->getId();
        dto.entityType = static_cast<uint8_t>(EntityType::CROP);
        dto.x = toU16(tile.getPosition().x);
        dto.y = toU16(tile.getPosition().y);
        dto.subType = static_cast<uint8_t>(crop->getSpecies());
        dto.state = static_cast<uint8_t>(crop->getState());
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }

    for (const FarmAnimal& animal: farm.getAnimals()) {
        EntityDTO dto;
        dto.id = animal.getId();
        dto.entityType = static_cast<uint8_t>(EntityType::ANIMAL);
        dto.x = toU16(animal.getPosition().x);
        dto.y = toU16(animal.getPosition().y);
        dto.subType = static_cast<uint8_t>(animal.getType());
        dto.state = animal.isProductReady() ? 1 : 0;
        dto.zone = static_cast<uint8_t>(MapZone::FARM);
        snapshot.entities.push_back(dto);
    }

    for (uint8_t level = DUNGEON_MIN_LEVEL; level <= DUNGEON_MAX_LEVEL; ++level) {
        const DungeonLevel& dungeonLevel = dungeon.getLevel(level);
        for (const RockNode& rock: dungeonLevel.getRocks()) {
            EntityDTO dto;
            dto.id = rock.getId();
            dto.entityType = static_cast<uint8_t>(EntityType::ROCK);
            dto.x = toU16(rock.getPosition().x);
            dto.y = toU16(rock.getPosition().y);
            dto.subType = static_cast<uint8_t>(rock.getMineralType());
            dto.state = rock.getIsMined() ? 1 : 0;
            dto.zone = static_cast<uint8_t>(MapZone::DUNGEON);
            dto.dungeonLevel = level;
            snapshot.entities.push_back(dto);
        }
        for (const auto& enemy: dungeonLevel.getEnemies()) {
            EntityDTO dto;
            dto.id = enemy->getId();
            dto.entityType = static_cast<uint8_t>(EntityType::ENEMY);
            dto.x = toU16(enemy->getPosition().x);
            dto.y = toU16(enemy->getPosition().y);
            dto.subType = static_cast<uint8_t>(enemy->getType());
            dto.state = enemy->getIsDead() ? 1 : 0;
            dto.zone = static_cast<uint8_t>(MapZone::DUNGEON);
            dto.dungeonLevel = level;
            snapshot.entities.push_back(dto);
        }
    }

    for (const GroundItem& ground: groundItems) {
        appendGroundItem(ground.stack, ground.position);
    }
    for (const AnimalProduct& product: farm.getDroppedProducts()) {
        const auto stack = ItemFactory::createFromAnimal(product);
        if (stack.has_value()) {
            appendGroundItem(*stack, MapPosition{product.position, MapZone::FARM, 0});
        }
    }

    return snapshot;
}

void GameWorld::setDayEndSaveCallback(DayEndSaveCallback callback) {
    dayEndSaveCallback = std::move(callback);
}

void GameWorld::setLastSnapshot(Snapshot snapshot) { lastSnapshot = std::move(snapshot); }

bool GameWorld::executeGameCommand(uint16_t clientId, GameCommand& command) {
    if (state != GameState::ACTIVE && state != GameState::DAY_ENDING) {
        return false;
    }

    auto playerIt = players.find(clientId);
    if (playerIt == players.end() || !isPlayerConnected(clientId)) {
        return false;
    }

    command.execute(*this);
    return true;
}
