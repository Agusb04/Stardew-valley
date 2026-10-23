#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "common/config/game_config.h"
#include "server/model/entities/player.h"

class GameWorld {
private:
    std::unordered_map<uint16_t, Player> players;

    // Reloj del juego. La duracion del dia se obtiene de GameRulesConfig.
    float dayDurationSeconds;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};

    bool checkAllPlayersReady() const;
    void advanceToNextDay();

public:
    // Se mantiene por compatibilidad con el codigo actual del Lobby.
    // Usa los valores por defecto de GameRulesConfig (MEDIUM = 840 segundos).
    GameWorld();
    explicit GameWorld(const GameRulesConfig& config);

    // Gestion de jugadores (despues tengo que ir agregando el resto de las cosas de model)
    void addPlayer(uint16_t id, const std::string& name, Position startPosition,
                   uint32_t initialGold);
    void removePlayer(uint16_t id);
    Player* getPlayer(uint16_t id);

    // Avance de la simulacion (llamado en cada tick del Game Loop)
    void updateTick(float deltaTime);

    // Getters del estado del mundo
    uint32_t getCurrentDay() const { return currentDay; }
    float getDayTimeSeconds() const { return currentDayTimeSeconds; }
};
