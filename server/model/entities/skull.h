#pragma once

#include "server/model/entities/enemy.h"

class Skull: public Enemy {
public:
    Skull(uint16_t id, EnemyType type, Position startPosition, const EnemyStatsConfig& statsConfig):
            Enemy(id, type, startPosition, statsConfig) {
        isImmortal = true;
    }

    void takeDamage(float /*damage*/) override {}
};
