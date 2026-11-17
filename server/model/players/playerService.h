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

    bool addPlayer(uint16_t id, const std::string& name, const CharacterAppearance& appearance,
                   std::size_t maxPlayers);
    // Persistencia: crea un jugador desde un guardado, desconectado. Si estaba en la mazmorra
    // reaparece en la cama de la granja. Devuelve false si el id ya existe. Lanza SaveError si el
    // guardado es inválido.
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

    bool movePlayer(uint16_t id, float dx, float dy, float deltaTime);
    bool movePlayerByCommand(uint16_t id, float dx, float dy);
    void advanceMoveBudgets(float deltaTime);

    bool selectSlot(uint16_t id, uint8_t slot);
    bool acceptEndDay(uint16_t id);

private:
    const GameConfig& config;
    GameMap& gameMap;
    std::unordered_map<uint16_t, Player> players;
    std::unordered_map<uint16_t, float> moveBudgetSeconds;
    std::unordered_set<uint16_t> connectedPlayers;
    std::mt19937 rng{std::random_device{}()};
};
