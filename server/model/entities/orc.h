#pragma once

#include <random>

#include "server/model/entities/enemy.h"

class Orc: public Enemy {
public:
    Orc(uint16_t id, Position startPosition, const EnemyStatsConfig& statsConfig):
            Enemy(id, EnemyType::ORC, startPosition, statsConfig) {}

    bool shouldDropSilver() const override {
        if (!isDead)
            return false;

        static std::mt19937 gen(1337 + id);
        std::uniform_int_distribution<int> dis(1, 100);
        return dis(gen) <= 20;
    }
};