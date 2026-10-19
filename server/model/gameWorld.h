#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>

#include "server/model/entities/player.h"

class GameWorld {
private:
    std::unordered_map<uint16_t, Player> players;

    // Reloj del juego
    // 1 día = 14 minutos reales = 840 segundos reales (20 horas in-game)
    static constexpr float DAY_DURATION_SECONDS = 840.0f;
    float currentDayTimeSeconds{0.0f};
    uint32_t currentDay{1};

    bool checkAllPlayersReady() const;
    void advanceToNextDay();

public:
    GameWorld();

    // Gestión de jugadores (despues tengo que ir agregando el resto de las cosas de model)
    void addPlayer(uint16_t id, const std::string& name, float startX, float startY,
                   uint32_t initialGold);
    void removePlayer(uint16_t id);
    Player* getPlayer(uint16_t id);

    // Avance de la simulación (llamado en cada tick del Game Loop)
    void updateTick(float deltaTime);

    // Getters del estado del mundo
    uint32_t getCurrentDay() const { return currentDay; }
    float getDayTimeSeconds() const { return currentDayTimeSeconds; }
};