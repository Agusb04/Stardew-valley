#pragma once

#include <cstdint>
#include <string>

enum class EnemyType : uint8_t {
    SKELETON,
    ORC,
    VAMPIRE_MALE,
    VAMPIRE_FEMALE,
    SKULL_BLUE_FLAME,
    SKULL_GREEN_FLAME
};

class Enemy {
private:
    uint16_t id;
    EnemyType type;

    float pos_x{0.0f};
    float pos_y{0.0f};

    float max_health{50.0f};
    float current_health{50.0f};
    float attack_damage{10.0f};
    float movement_speed{40.0f};

    bool is_dead{false};
    bool is_immortal{false};

    // Mecánicas de reaparición / Frenesí
    float respawn_timer{0.0f};  // Para Esqueletos y Vampiros
    bool is_in_frenzy{false};   // Para Vampiros
    uint16_t partner_id{0};     // Vinculo entre la parejita de Vampiros

    void configure_stats_by_type();

public:
    Enemy(uint16_t id, EnemyType type, float start_x, float start_y, uint16_t partner_id = 0);

    // Actualización de estado (Llamado en cada tick)
    void update_tick(float delta_time);

    void take_damage(float damage);
    void enter_frenzy();           // Activa el buff x2 para Vampiro/Vampira
    bool try_revive_from_blood();  // Trigger si un jugador es herido/muere cerca

    // Movimiento
    void move_towards(float target_x, float target_y, float delta_time);

    // Loot / Recompensas al morir
    uint32_t calculate_gold_drop() const;
    bool should_drop_silver() const;  // 20% para Orcos

    // Getters
    uint16_t get_id() const { return id; }
    EnemyType get_type() const { return type; }
    float get_pos_x() const { return pos_x; }
    float get_pos_y() const { return pos_y; }
    float get_attack_damage() const { return attack_damage; }
    bool get_is_dead() const { return is_dead; }
    bool get_is_immortal() const { return is_immortal; }
    uint16_t get_partner_id() const { return partner_id; }
};