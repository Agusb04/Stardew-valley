#pragma once

#include <random>

#include "server/model/entities/enemy.h"

class Orc: public Enemy {
public:
    Orc(uint16_t id, Position startPosition): Enemy(id, EnemyType::ORC, startPosition) {
        maxHealth = 70.0f;
        currentHealth = maxHealth;
        attackDamage = 20.0f;
        movementSpeed = 35.0f;
    }

    bool shouldDropSilver() const override {
        if (!isDead)
            return false;

        static std::mt19937 gen(1337 + id);
        std::uniform_int_distribution<int> dis(1, 100);
        return dis(gen) <= 20;
    }
};