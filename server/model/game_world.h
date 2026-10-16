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
    float current_day_time_seconds{0.0f};
    uint32_t current_day{1};

    bool check_all_players_ready() const;
    void advance_to_next_day();

public:
    GameWorld();

    // Gestión de jugadores (despues tengo que ir agregando el resto de las cosas de model)
    void add_player(uint16_t id, const std::string& name, float start_x, float start_y,
                    uint32_t initial_gold);
    void remove_player(uint16_t id);
    Player* get_player(uint16_t id);

    // Avance de la simulación (llamado en cada tick del Game Loop)
    void update_tick(float delta_time);

    // Getters del estado del mundo
    uint32_t get_current_day() const { return current_day; }
    float get_day_time_seconds() const { return current_day_time_seconds; }
};