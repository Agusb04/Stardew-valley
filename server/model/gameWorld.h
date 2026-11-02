#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "common/commands/GameCommand.h"
#include "common/config/game_config.h"
#include "common/constants/lobby/GameInfo.h"
#include "common/snapshots/Snapshot.h"
#include "server/gameMode.h"
#include "server/gameState.h"
#include "server/model/dungeon/dungeon.h"
#include "server/model/entities/player.h"
#include "server/model/farming/farm.h"
#include "server/model/map/gameMap.h"

class GameWorld {
private:
    // La config vive fuera del mundo (en el main del servidor) y debe sobrevivirlo.
    const GameConfig& config;

    GameInfo gameInfo;
    GameMode mode{GameMode::SINGLE_PLAYER};
    GameState state{GameState::ACTIVE};

    Farm farm;
    Dungeon dungeon;
    GameMap gameMap;

    std::unordered_map<uint16_t, Player> players;
    std::unordered_set<uint16_t> connectedPlayers;
    std::mt19937 rng{std::random_device{}()};

    // Reloj del juego. La duracion del dia sale de GameRulesConfig.
    float dayDurationSeconds;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};
    uint32_t snapshotTickId{0};

    std::optional<Snapshot> lastSnapshot;

    bool checkAllPlayersReady() const;
    void advanceToNextDay();
    float getSecondsPerGameHour() const { return dayDurationSeconds / GAME_HOURS_PER_DAY; }

public:
    explicit GameWorld(const GameConfig& config);
    GameWorld(const GameConfig& config, GameMode mode, GameInfo gameInfo);

    GameWorld(const GameWorld&) = delete;
    GameWorld& operator=(const GameWorld&) = delete;

    GameWorld(GameWorld&&) = default;
    GameWorld& operator=(GameWorld&&) = default;

    // Crea al jugador con la config, el spawn de la granja y el oro inicial aleatorio.
    // Devuelve false si la partida esta llena (game.max_players) o el id ya existe.
    bool addPlayer(uint16_t id, const std::string& name);
    void removePlayer(uint16_t id);
    void disconnectPlayer(uint16_t id);
    bool reconnectPlayer(uint16_t oldId, uint16_t newId);
    Player* getPlayer(uint16_t id);
    const Player* getPlayer(uint16_t id) const;
    std::optional<uint16_t> findPlayerByName(const std::string& name) const;
    const std::unordered_map<uint16_t, Player>& getPlayers() const { return players; }

    bool isPlayerConnected(uint16_t id) const;
    bool hasConnectedPlayers() const { return !connectedPlayers.empty(); }
    std::size_t getConnectedPlayerCount() const { return connectedPlayers.size(); }

    GameState getState() const { return state; }
    GameMode getMode() const { return mode; }
    void setMode(GameMode newMode) { mode = newMode; }
    void activate() { state = GameState::ACTIVE; }
    void pause() { state = GameState::PAUSED; }
    void finish() { state = GameState::FINISHED; }

    const GameInfo& getGameInfo() const { return gameInfo; }
    GameInfo toGameInfo() const;

    Farm& getFarm() { return farm; }
    const Farm& getFarm() const { return farm; }
    Dungeon& getDungeon() { return dungeon; }
    const Dungeon& getDungeon() const { return dungeon; }
    GameMap& getGameMap() { return gameMap; }
    const GameMap& getGameMap() const { return gameMap; }

    // Avance de la simulacion (llamado en cada tick del Game Loop)
    void updateTick(float deltaTime);

    // Movimiento y cambio de zona sincronizados con GameMap.
    bool movePlayer(uint16_t id, float dx, float dy, float deltaTime);
    bool changePlayerZone(uint16_t id, const MapPosition& destination);

    // Getters del estado del mundo
    uint32_t getCurrentDay() const { return currentDay; }
    float getDayTimeSeconds() const { return currentDayTimeSeconds; }
    uint8_t getHour() const;
    uint8_t getMinute() const;

    Snapshot makeSnapshot(std::optional<uint16_t> viewerId = std::nullopt,
                          bool includeDisconnected = true) const;
    void setLastSnapshot(Snapshot snapshot);
    const std::optional<Snapshot>& getLastSnapshot() const { return lastSnapshot; }

    bool executeGameCommand(uint16_t clientId, GameCommand& command);
};
