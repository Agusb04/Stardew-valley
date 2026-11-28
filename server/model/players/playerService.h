#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "common/config/game_config.h"
#include "common/constants/model/CharacterAppearance.h"
#include "server/model/entities/player.h"
#include "server/model/map/gameMap.h"

class PlayerService {
public:
    PlayerService(const GameConfig& config, GameMap& gameMap);

    // La posición frente a la cama de ese jugador (cada uno tiene la suya).
    MapPosition bedOf(const Player& player) const;

    bool addPlayer(uint16_t id, const std::string& name, const CharacterAppearance& appearance,
                   std::size_t maxPlayers);
    // Persistencia: crea un jugador desde un guardado, desconectado. Si estaba en la mazmorra
    // (o en una posición que el mapa no permite) reaparece en la cama de la cabaña. Devuelve false
    // si el id ya existe. Lanza SaveError si el guardado es inválido.
    bool restorePlayer(uint16_t id, const PlayerSave& save);
    void removePlayer(uint16_t id);
    void disconnectPlayer(uint16_t id);
    bool reconnectPlayer(uint16_t oldId, uint16_t newId);

    // Acceso con lifetime explícito: el callback recibe una referencia válida sólo dentro
    // de la llamada. Devuelve false si el jugador no existe.
    template <typename F>
    bool withPlayer(uint16_t id, F&& action) {
        const auto it = players.find(id);
        if (it == players.end()) {
            return false;
        }
        std::forward<F>(action)(it->second);
        return true;
    }

    template <typename F>
    bool withPlayer(uint16_t id, F&& action) const {
        const auto it = players.find(id);
        if (it == players.end()) {
            return false;
        }
        std::forward<F>(action)(it->second);
        return true;
    }

    template <typename F>
    void forEachPlayer(F&& action) {
        for (auto& entry: players) {
            std::forward<F>(action)(entry.first, entry.second);
        }
    }

    template <typename F>
    void forEachPlayer(F&& action) const {
        for (const auto& entry: players) {
            std::forward<F>(action)(entry.first, entry.second);
        }
    }

    bool hasPlayer(uint16_t id) const { return players.count(id) != 0; }
    Player* getPlayer(uint16_t id);
    const Player* getPlayer(uint16_t id) const;
    std::optional<uint16_t> findPlayerByName(const std::string& name) const;

    const std::unordered_map<uint16_t, Player>& getPlayers() const { return players; }
    const std::unordered_set<uint16_t>& getConnectedPlayers() const { return connectedPlayers; }

    bool isPlayerConnected(uint16_t id) const;
    bool hasConnectedPlayers() const { return !connectedPlayers.empty(); }
    std::size_t getConnectedPlayerCount() const { return connectedPlayers.size(); }

    // Resultado de un intento de movimiento. Si el paso cruza una puerta o escalera el servicio NO
    // mueve al jugador: devuelve el destino en `portal` y es el mundo quien hace el cambio de zona
    // (porque eso dispara reglas del juego, como las del centro comunitario al salir de la
    // mazmorra).
    struct MoveResult {
        bool moved{false};                  // el jugador se movió o llegó a una puerta
        std::optional<MapPosition> portal;  // destino si el paso cruza una puerta o escalera
    };

    MoveResult movePlayer(uint16_t id, float dx, float dy, float deltaTime, bool running = false);
    MoveResult movePlayerByCommand(uint16_t id, float dx, float dy, bool running = false);
    void setMovementBlocker(std::function<bool(const MapPosition&, const MapPosition&)> blocker) {
        movementBlocked = std::move(blocker);
    }
    void advanceMoveBudgets(float deltaTime);
    void advanceActions(float deltaTime);
    void setPortalCooldown(uint16_t id);

    const GameMap& getMap() const { return gameMap; }

    bool selectSlot(uint16_t id, uint8_t slot);
    bool acceptEndDay(uint16_t id);

private:
    uint8_t firstFreeBed() const;
    const GameConfig& config;
    GameMap& gameMap;
    std::function<bool(const MapPosition&, const MapPosition&)> movementBlocked;
    std::unordered_map<uint16_t, Player> players;
    std::unordered_map<uint16_t, float> moveBudgetSeconds;
    std::unordered_map<uint16_t, float> portalCooldownSeconds;
    std::unordered_set<uint16_t> connectedPlayers;
    std::mt19937 rng{std::random_device{}()};
};
