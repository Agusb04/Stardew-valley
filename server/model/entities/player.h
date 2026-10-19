#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "server/model/entities/inventory.h"

enum class PlayerState : uint8_t {
    NORMAL,
    WEAKENED,    // Vida <= 20% (Efectividad reducida al 50%)
    TIRED,       // Energía <= 10% (Velocidad reducida al 50%)
    UNCONSCIOUS  // Vida == 0 o Energía == 0 (Cae inconsciente, finaliza jornada)
};

class Player {
private:
    uint16_t id;
    std::string name;

    // Posición en el mapa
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

    Inventory inventory;

    void update_states();

public:
    Player(uint16_t id, std::string name, float starting_pos_x, float starting_pos_y,
           uint32_t starting_golden_coins);

    // Movimiento
    void move(float dx, float dy, float delta_time);
    float get_speed_multiplier() const;

    // Modificadores de eficacia de combate/herramientas (Enunciado: Vida <= 20% -> 50% efectividad)
    float get_effectiveness_multiplier() const;

    // Gestión de vida y energía
    void consume_energy(float amount);
    void take_damage(float amount);
    void heal(float amount);
    void restore_energy(float amount);

    // Transición de día
    void start_new_day(bool slept_in_bed);
    void set_ready_for_next_day(bool ready);
    bool is_ready_for_next_day() const;

    // Delegación de gestión de Inventario
    bool add_item(const Item& item, uint8_t quantity = 1);
    bool remove_item(uint8_t slot_index, uint8_t quantity = 1);
    std::optional<ItemStack> get_inventory_slot(uint8_t slot_index) const;
    bool is_holding_tool(uint8_t slot_index) const;

    // Getters y Setters
    uint16_t get_id() const { return id; }
    const std::string& get_name() const { return name; }
    float get_pos_x() const { return pos_x; }
    float get_pos_y() const { return pos_y; }
    float get_health() const { return current_health; }
    float get_energy() const { return current_energy; }
    float get_max_health() const { return max_health; }
    float get_max_energy() const { return max_energy; }
    uint32_t get_golden_coins() const { return golden_coins; }
    bool get_is_unconscious() const { return is_unconscious; }

    // Economía
    void add_golden_coins(uint32_t amount) { golden_coins += amount; }
    bool deduct_golden_coins(uint32_t amount);

    // Cheats
    void set_health(float value);
    void set_energy(float value);
    void apply_permanent_vital_buff(float percentage);  // Recompensa del Set de Pelea (+25%)
};