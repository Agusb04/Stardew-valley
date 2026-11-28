#pragma once

#include <random>

#include "server/model/entities/enemy.h"

class Orc: public Enemy {
private:
    uint16_t hordeId{0};

public:
    Orc(uint16_t id, Position startPosition, const EnemyStatsConfig& statsConfig):
            Orc(id, startPosition, 0, statsConfig) {}

    Orc(uint16_t id, Position startPosition, uint16_t hordeId, const EnemyStatsConfig& statsConfig):
            Enemy(id, EnemyType::ORC, startPosition, statsConfig), hordeId(hordeId) {}

    uint16_t getHordeId() const { return hordeId; }

    bool shouldDropSilver() const override {
        if (!isDead)
            return false;

        static thread_local std::mt19937 gen{std::random_device{}()};
        std::uniform_int_distribution<int> dis(1, 100);
        return dis(gen) <= 20;
    }
};
