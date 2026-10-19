#include "server/model/entities/enemy.h"

#include <cmath>
#include <random>

Enemy::Enemy(uint16_t id, EnemyType type, float start_x, float start_y, uint16_t partner_id):
        id(id), type(type), pos_x(start_x), pos_y(start_y), partner_id(partner_id) {
    configure_stats_by_type();
}

void Enemy::configure_stats_by_type() {
    switch (type) {
        case EnemyType::SKELETON:
            max_health = 40.0f;
            attack_damage = 10.0f;
            movement_speed = 30.0f;
            break;
        case EnemyType::ORC:
            max_health = 70.0f;
            attack_damage = 20.0f;
            movement_speed = 35.0f;
            break;
        case EnemyType::VAMPIRE_MALE:
            max_health = 120.0f;
            attack_damage = 40.0f;
            movement_speed = 45.0f;  // Golpea más fuerte
            break;
        case EnemyType::VAMPIRE_FEMALE:
            max_health = 100.0f;
            attack_damage = 25.0f;
            movement_speed = 70.0f;  // Más rápida
            break;
        case EnemyType::SKULL_BLUE_FLAME:
            max_health = 1.0f;
            attack_damage = 15.0f;
            movement_speed = 25.0f;
            is_immortal = true;
            break;
        case EnemyType::SKULL_GREEN_FLAME:
            max_health = 1.0f;
            attack_damage = 30.0f;
            movement_speed = 12.5f;  // Doble daño, mitad velocidad
            is_immortal = true;
            break;
    }
    current_health = max_health;
}

void Enemy::take_damage(float damage) {
    if (is_immortal || is_dead)
        return;

    current_health -= damage;
    if (current_health <= 0.0f) {
        current_health = 0.0f;
        is_dead = true;

        if (type == EnemyType::SKELETON) {
            respawn_timer = 10.0f;  // 10 segundos para revivir
        }
    }
}

void Enemy::enter_frenzy() {
    if (is_in_frenzy || is_dead)
        return;

    is_in_frenzy = true;
    if (type == EnemyType::VAMPIRE_MALE) {
        attack_damage *= 2.0f;  // Duplica su fuerza
    } else if (type == EnemyType::VAMPIRE_FEMALE) {
        movement_speed *= 2.0f;  // Duplica su velocidad
    }
}

void Enemy::update_tick(float delta_time) {
    if (is_dead && type == EnemyType::SKELETON) {
        respawn_timer -= delta_time;
        if (respawn_timer <= 0.0f) {
            is_dead = false;
            current_health = max_health;
        }
    }
}

bool Enemy::should_drop_silver() const {
    if (type != EnemyType::ORC || !is_dead)
        return false;

    // 20% probabilidad
    static std::mt19937 gen(1337);
    std::uniform_int_distribution<> dis(1, 100);
    return dis(gen) <= 20;
}