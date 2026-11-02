#pragma once

#include <cstdint>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>

#include "common/commands/GameCommand.h"
#include "common/config/game_config.h"
#include "server/model/entities/player.h"

class GameWorld {
private:
    // La config vive fuera del mundo (en el main del servidor) y debe sobrevivirlo.
    const GameConfig& config;

    std::unordered_map<uint16_t, Player> players;
    std::mt19937 rng{std::random_device{}()};

    // Reloj del juego. La duracion del dia sale de GameRulesConfig.
    float dayDurationSeconds;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};

    bool checkAllPlayersReady() const;
    void advanceToNextDay();

public:
    explicit GameWorld(const GameConfig& config);

    GameWorld(const GameWorld&) = delete;
    GameWorld& operator=(const GameWorld&) = delete;

    GameWorld(GameWorld&&) = default;
    GameWorld& operator=(GameWorld&&) = default;

    // Crea al jugador con la config, el spawn de la granja y el oro inicial aleatorio.
    // Devuelve false si la partida esta llena (game.max_players) o el id ya existe.
    bool addPlayer(uint16_t id, const std::string& name);
    void removePlayer(uint16_t id);
    Player* getPlayer(uint16_t id);

    // Avance de la simulacion (llamado en cada tick del Game Loop)
    void updateTick(float deltaTime);

    // Getters del estado del mundo
    uint32_t getCurrentDay() const { return currentDay; }
    float getDayTimeSeconds() const { return currentDayTimeSeconds; }

    bool executeGameCommand(uint16_t clientId, GameCommand& command);
};
