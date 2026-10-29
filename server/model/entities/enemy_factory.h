#pragma once

#include <memory>

#include "common/config/game_config.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/orc.h"
#include "server/model/entities/skeleton.h"
#include "server/model/entities/skull.h"
#include "server/model/entities/vampire.h"

class EnemyFactory {
private:
    const GameConfig& config;

public:
    explicit EnemyFactory(const GameConfig& config): config(config) {}

    std::unique_ptr<Enemy> createEnemy(uint16_t id, EnemyType type, Position position,
                                       uint16_t partnerId = 0, uint16_t hordeId = 0) const {
        const EnemyStatsConfig& stats = config.enemies.at(type);

        switch (type) {
            case EnemyType::SKELETON:
                return std::make_unique<Skeleton>(id, position, stats);
            case EnemyType::ORC:
                return std::make_unique<Orc>(id, position, hordeId, stats);
            case EnemyType::VAMPIRE_MALE:
            case EnemyType::VAMPIRE_FEMALE:
                return std::make_unique<Vampire>(id, type, position, partnerId, stats);
            case EnemyType::SKULL_BLUE_FLAME:
            case EnemyType::SKULL_GREEN_FLAME:
                return std::make_unique<Skull>(id, type, position, stats);
        }
        return nullptr;
    }
};
