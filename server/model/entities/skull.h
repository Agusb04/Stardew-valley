#pragma once

#include "server/model/entities/enemy.h"

class Skull: public Enemy {
public:
    Skull(uint16_t id, EnemyType type, Position startPosition): Enemy(id, type, startPosition) {
        maxHealth = 1.0f;
        currentHealth = 1.0f;
        isImmortal = true;

        if (type == EnemyType::SKULL_BLUE_FLAME) {
            attackDamage = 15.0f;
            movementSpeed = 25.0f;
        } else {
            attackDamage = 30.0f;
            movementSpeed = 12.5f;
        }
    }

    void takeDamage(float damage) override {}
};