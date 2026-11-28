#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "common/config/game_config.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/constants/model/BundleId.h"
#include "common/constants/model/CheatCode.h"
#include "common/constants/model/CropSpecies.h"
#include "common/constants/model/Direction.h"
#include "common/constants/model/PointOfInterest.h"
#include "common/constants/model/Tools.h"
#include "common/notifications/Notification.h"
#include "common/snapshots/Snapshot.h"
#include "server/commands/GameCommand.h"
#include "server/gameMode.h"
#include "server/gameState.h"
#include "server/model/community/communityCenterService.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/chest.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/items/groundItemService.h"
#include "server/model/map/gameMap.h"
#include "server/model/merchants/animalTradeService.h"
#include "server/model/merchants/npcInteractionService.h"
#include "server/model/notifications/notificationBus.h"
#include "server/model/players/playerActionService.h"
#include "server/model/players/playerService.h"
#include "server/model/social/chatService.h"
#include "server/model/social/giftService.h"
#include "server/model/social/socialService.h"
#include "server/model/world/cheatService.h"
#include "server/model/world/placedObjectService.h"
#include "server/model/world/worldClock.h"
#include "server/model/world/worldObjectService.h"
#include "server/model/world/worldPersistenceService.h"
#include "server/model/world/worldProgressionService.h"

class GameWorld {
    friend class CheatService;
    friend class WorldPersistenceService;

public:
    using DayEndSaveCallback = std::function<void(const Snapshot&)>;
    // Igual que DayEndSaveCallback pero recibe el mundo, para guardar su estado interno.

private:
    // La config vive fuera del mundo (en el main del servidor) y debe sobrevivirlo.
    const GameConfig& config;

    GameInfo gameInfo;
    GameMode mode{GameMode::SINGLE_PLAYER};
    GameState state{GameState::ACTIVE};

    Farm farm;
    Dungeon dungeon;
    GameMap gameMap;
    PlayerService playerService;
    AnimalTradeService animalTrades;
    NpcInteractionService npcInteractions;

    GroundItemService groundItems;
    WorldObjectService worldObjects;
    PlacedObjectService placedObjects;
    NotificationBus notifications;
    ChatService chat;
    CommunityCenterService communityCenterService;
    CheatService cheats;
    SocialService social;
    std::mt19937 rng{std::random_device{}()};
    PlayerActionService playerActions;

    // Reloj del juego. La duracion del dia sale de GameRulesConfig.
    WorldClock clock;
    WorldProgressionService progression;
    uint32_t snapshotTickId{0};

    std::optional<Snapshot> lastSnapshot;
    DayEndSaveCallback dayEndSaveCallback;

    void collectFarmNotifications();

    void handleBundleEvent(BundleId id, const BundleEvent& event);

    bool applyMove(uint16_t id, const PlayerService::MoveResult& result);

public:
    // Con el mundo por defecto de la config (config.maps.default_map). Lanza MapLoadError si no se
    // puede cargar.
    explicit GameWorld(const GameConfig& config);
    // `world` es el mundo que se juega: de él salen la colisión, las puertas, las posiciones de los
    // comerciantes y la cama, y las celdas donde aparecen rocas y enemigos en la mazmorra.
    GameWorld(const GameConfig& config, GameMode mode, GameInfo gameInfo,
              std::shared_ptr<const WorldMap> world);

    GameWorld(const GameWorld&) = delete;
    GameWorld& operator=(const GameWorld&) = delete;

    GameWorld(GameWorld&&) = delete;
    GameWorld& operator=(GameWorld&&) = delete;

    // Crea al jugador con la config, el spawn de la granja y el oro inicial aleatorio.
    // Devuelve false si la partida esta llena (game.max_players) o el id ya existe.
    bool addPlayer(uint16_t id, const std::string& name,
                   const CharacterAppearance& appearance = {});
    void removePlayer(uint16_t id);
    void disconnectPlayer(uint16_t id);
    bool reconnectPlayer(uint16_t oldId, uint16_t newId);
    bool hasPlayer(uint16_t id) const { return playerService.hasPlayer(id); }

    // Sólo compatibilidad con los tests actuales: el código de producción usa withPlayer.
    Player* getPlayer(uint16_t id) { return playerService.getPlayer(id); }
    const Player* getPlayer(uint16_t id) const { return playerService.getPlayer(id); }

    template <typename F>
    bool withPlayer(uint16_t id, F&& action) {
        return playerService.withPlayer(id, std::forward<F>(action));
    }

    template <typename F>
    bool withPlayer(uint16_t id, F&& action) const {
        return playerService.withPlayer(id, std::forward<F>(action));
    }

    std::optional<uint16_t> findPlayerByName(const std::string& name) const;
    const std::unordered_map<uint16_t, Player>& getPlayers() const {
        return playerService.getPlayers();
    }

    bool isPlayerConnected(uint16_t id) const;
    bool hasConnectedPlayers() const { return playerService.hasConnectedPlayers(); }
    std::size_t getConnectedPlayerCount() const { return playerService.getConnectedPlayerCount(); }

    GameState getState() const { return state; }
    bool isDayEnding() const { return state == GameState::DAY_ENDING; }
    GameMode getMode() const { return mode; }
    void setMode(GameMode newMode) { mode = newMode; }
    void setMaxPlayers(uint8_t maxPlayers) { gameInfo.maxPlayers = maxPlayers; }
    void activate() { state = GameState::ACTIVE; }
    void pause() { state = GameState::PAUSED; }
    void finish() {
        if (state == GameState::FINISHED) {
            return;
        }
        state = GameState::FINISHED;
        // El snapshot final tiene que llevar un tick nuevo: el cliente descarta los que no avanzan.
        snapshotTickId++;
    }

    const GameInfo& getGameInfo() const { return gameInfo; }
    GameInfo toGameInfo() const;

    // Las versiones const son las únicas que usa el código de producción. Las sobrecargas
    // mutables quedan sólo hasta que se borren los tests que las invocan directamente.
    const Farm& getFarm() const { return farm; }
    const Dungeon& getDungeon() const { return dungeon; }
    const GameMap& getGameMap() const { return gameMap; }
    const NpcInteractionService& getNpcInteractions() const { return npcInteractions; }
    const CommunityCenter& getCommunityCenter() const {
        return communityCenterService.getCommunityCenter();
    }

    // Compatibilidad con tests (no usar desde producción).
    Farm& getFarm() { return farm; }
    Dungeon& getDungeon() { return dungeon; }
    GameMap& getGameMap() { return gameMap; }
    NpcInteractionService& getNpcInteractions() { return npcInteractions; }
    CommunityCenter& getCommunityCenter() { return communityCenterService.getCommunityCenter(); }
    bool isMarketRewardActive() const { return communityCenterService.isMarketRewardActive(); }

    // Ítems tirados al suelo (por ejemplo, por inventario lleno).
    const std::vector<GroundItem>& getGroundItems() const { return groundItems.getItems(); }

    // Cofres y decoraciones: delegados a WorldObjectService.
    uint16_t addChest(const Position& position) { return worldObjects.addChest(position); }
    const std::vector<Chest>& getChests() const { return worldObjects.getChests(); }
    const std::vector<PlacedDecoration>& getDecorations() const {
        return worldObjects.getDecorations();
    }
    bool interactWithChest(uint16_t playerId, uint16_t chestId, uint8_t playerSlot,
                           uint8_t chestSlot, uint8_t quantity, bool deposit);
    // Reaparece al jugador inconsciente en la cama, con la mitad de vida y energía.
    bool respawnPlayer(uint16_t playerId);
    // Coloca el ítem del slot: una decoración o un animal (que pasa a vivir en la granja).
    bool placeDecoration(uint16_t playerId, uint8_t slot, const Position& position);
    // Mueve un mueble colocado; la zona se toma de donde esté el jugador (granja o cabaña).
    bool moveDecoration(uint16_t playerId, uint16_t objectId, uint8_t objectType,
                        const Position& position);
    // Devuelve el objeto al inventario; un cofre solo si está vacío.
    bool pickupObject(uint16_t playerId, uint16_t objectId, uint8_t objectType);

    // Notificaciones pendientes de enviar al cliente.
    const std::vector<Notification>& getNotifications() const { return notifications.getPending(); }
    std::vector<Notification> takeNotifications();
    // Encola una notificación para los jugadores que estén en su zona y nivel.
    void queueNotification(const Notification& notification);

    // Avance de la simulacion (llamado en cada tick del Game Loop)
    void updateTick(float deltaTime);

    // Movimiento y cambio de zona sincronizados con GameMap.
    bool movePlayer(uint16_t id, float dx, float dy, float deltaTime);
    // Movimiento pedido por un cliente: avanza un paso fijo, pero solo si el jugador acumuló
    // tiempo de movimiento suficiente. Limita la velocidad sin importar cuántos comandos lleguen.
    bool movePlayerByCommand(uint16_t id, float dx, float dy, bool running = false);
    // Cambia la dirección de mirada sin desplazar al jugador (comando FACE_DIRECTION).
    bool faceDirection(uint16_t id, Direction direction);
    bool changePlayerZone(uint16_t id, const MapPosition& destination);

    // Planta en el tile inmediatamente delante del jugador, según su orientación,
    // consumiendo una semilla. Si el plantado falla, la semilla se devuelve.
    bool plantCrop(uint16_t playerId, CropSpecies species);

    // Tira al suelo, delante del jugador, hasta `quantity` unidades del slot (no herramientas).
    bool dropItem(uint16_t playerId, uint8_t slot, uint8_t quantity);

    // Acciones de los comandos de juego.
    bool selectSlot(uint16_t playerId, uint8_t slot);
    bool useTool(uint16_t playerId, Tools tool);
    bool harvestCrop(uint16_t playerId);
    bool collectAnimalProduct(uint16_t playerId);
    bool attack(uint16_t playerId, Direction direction);

    // Interacción con NPC comerciantes: click por proximidad y chat con comandos.
    bool interactWithNpc(uint16_t playerId, PointOfInterest poi);
    bool sendNpcChat(uint16_t playerId, const std::string& text);
    void closeNpcChat(uint16_t playerId);

    // Centro comunitario: donaciones de ítems y dinero.
    bool donateBundleItem(uint16_t playerId, BundleId bundle, uint8_t slot, uint8_t quantity);
    bool donateMoney(uint16_t playerId, uint32_t amount);
    bool acceptEndDay(uint16_t playerId);
    bool setSleeping(uint16_t playerId, bool sleeping);

    // Cheats pedidos por el enunciado: se aplican siempre en el servidor.
    void applyCheat(uint16_t playerId, CheatCode code, uint8_t bundle, int32_t amount) {
        cheats.apply(playerId, code, bundle, amount);
    }

    // Chat y regalos
    bool sendChat(uint16_t senderId, const std::string& text);
    bool sendBroadcastChat(uint16_t senderId, const std::string& text);
    bool sendPrivateChat(uint16_t senderId, const std::string& recipientName,
                         const std::string& text);
    bool offerGift(uint16_t senderId, uint16_t recipientId, uint8_t slot, uint8_t quantity);
    bool respondToGift(uint16_t recipientId, uint32_t giftId, bool accept);
    void cancelGiftsFor(uint16_t playerId);

    std::vector<PendingChat> takePendingChats();
    std::vector<PendingGiftOffer> takePendingGiftOffers();
    std::vector<PendingGiftResult> takePendingGiftResults();

    // Getters del estado del mundo
    uint32_t getCurrentDay() const { return clock.getCurrentDay(); }
    float getDayTimeSeconds() const { return clock.getDayTimeSeconds(); }
    uint8_t getHour() const { return clock.getHour(); }
    uint8_t getMinute() const { return clock.getMinute(); }

    Snapshot makeSnapshot(std::optional<uint16_t> viewerId = std::nullopt,
                          bool includeDisconnected = true) const;
    // Se invoca una sola vez por transición de fin de día, antes de avanzar al día siguiente.
    void setDayEndSaveCallback(DayEndSaveCallback callback);
    void setLastSnapshot(Snapshot snapshot);

    // Persistencia. captureState guarda el estado interno de la partida (jugadores por nombre,
    // granja, centro comunitario, reloj, ítems del suelo); NO guarda la mazmorra (se regenera), el
    // chat, los regalos ni las notificaciones, y deja vacíos el código de invitación y los tokens
    // (los completa quien conoce la partida: Lobby/GameLoop).
    SaveData captureState() const { return WorldPersistenceService::capture(*this); }
    // Restaura sobre un mundo recién creado (sin jugadores). Los jugadores quedan desconectados con
    // IDs provisorios (se remapean al reconectar por nombre) y la partida queda en pausa. Lanza
    // SaveError ante datos inválidos: en ese caso el mundo queda a medias y hay que descartarlo.
    void restoreState(const SaveData& save) { WorldPersistenceService::restore(*this, save); }
    const std::optional<Snapshot>& getLastSnapshot() const { return lastSnapshot; }

    bool executeGameCommand(uint16_t clientId, GameCommand& command);
};
