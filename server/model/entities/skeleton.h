#pragma once

#include "server/model/entities/enemy.h"

class Skeleton: public Enemy {
private:
    static constexpr float RESPAWN_TIME = 10.0f;
    float respawnTimer{0.0f};

public:
    Skeleton(uint16_t id, Position startPosition, const EnemyStatsConfig& statsConfig):
            Enemy(id, EnemyType::SKELETON, startPosition, statsConfig) {}

    void onDeath() override { respawnTimer = RESPAWN_TIME; }

    void updateTick(float deltaTime) override {
        Enemy::updateTick(deltaTime);
        if (isDead) {
            respawnTimer -= deltaTime;
            if (respawnTimer <= 0.0f) {
                isDead = false;
                currentHealth = maxHealth;
            }
        }
    }
};
