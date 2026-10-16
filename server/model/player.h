#pragma once

#include <cstdint>
#include <string>

enum class PlayerState : uint8_t {
    NORMAL,
    TIRED,       // Energía <= 10% (velocidad reducida al 50%)
    UNCONSCIOUS  // Vida o Energía == 0 (cae inconsciente, finaliza jornada)
};

class Player {
private:
    uint16_t id;
    std::string name;

    // Posicion en el mapa
    float pos_x{0.0f};
    float pos_y{0.0f};

    // Atributos vitales

    float max_health{100.0f};
    float current_health{100.0f};

    float max_energy{100.0f};
    float current_energy{100.0f};

    // Dinero

    uint32_t golden_coins{0};

    // Estado del ciclo diario
    bool is_unconscious{false};
    bool ready_for_next_day{false};

    void update_states();

public:
    Player(uint16_t id, std::string name, float starting_pos_x, float starting_pos_y,
           uint32_t starting_golden_coins);

    void move(float dx, float dy, float delta_time);

    // Movimiento
    void move(float dx, float dy, float delta_time);
    float get_speed_multiplier() const;

    // Gestion de vida y energia
    void consume_energy(float amount);
    void take_damage(float amount);
    void heal(float amount);
    void restore_energy(float amount);

    // Transicion de dia

    void start_new_day(bool slept_in_bed);
    void set_ready_for_next_day(bool ready);
    bool is_ready_for_next_day() const;

    // Getters
    uint16_t get_id() const { return id; }
    const std::string& get_name() const { return name; }
    float get_pos_x() const { return pos_x; }
    float get_pos_y() const { return pos_y; }
    float get_health() const { return current_health; }
    float get_energy() const { return current_energy; }
    uint32_t get_golden_coins() const { return golden_coins; }
    bool get_is_unconscious() const { return is_unconscious; }

    // Economia
    void add_golden_coins(uint32_t amount) { golden_coins += amount; }

    bool deduct_golden_coins(uint32_t amount);
};