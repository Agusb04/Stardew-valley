#pragma once

#include "server/model/entities/enemy.h"

class Skeleton: public Enemy {
private:
    float respawnTimer{0.0f};

public:
    Skeleton(uint16_t id, Position startPosition): Enemy(id, EnemyType::SKELETON, startPosition) {
        maxHealth = 40.0f;
        currentHealth = maxHealth;
        attackDamage = 10.0f;
        movementSpeed = 30.0f;
    }

    void onDeath() override { respawnTimer = 10.0f; }

    void updateTick(float deltaTime) override {
        if (isDead) {
            respawnTimer -= deltaTime;
            if (respawnTimer <= 0.0f) {
                isDead = false;
                currentHealth = maxHealth;
            }
        }
    }
};