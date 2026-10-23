#pragma once

#include <memory>

#include "server/model/entities/enemy.h"
#include "server/model/entities/orc.h"
#include "server/model/entities/skeleton.h"
#include "server/model/entities/skull.h"
#include "server/model/entities/vampire.h"

class EnemyFactory {
public:
    static std::unique_ptr<Enemy> createEnemy(uint16_t id, EnemyType type, Position position,
                                              uint16_t partnerId = 0) {
        switch (type) {
            case EnemyType::SKELETON:
                return std::make_unique<Skeleton>(id, position);
            case EnemyType::ORC:
                return std::make_unique<Orc>(id, position);
            case EnemyType::VAMPIRE_MALE:
            case EnemyType::VAMPIRE_FEMALE:
                return std::make_unique<Vampire>(id, type, position, partnerId);
            case EnemyType::SKULL_BLUE_FLAME:
            case EnemyType::SKULL_GREEN_FLAME:
                return std::make_unique<Skull>(id, type, position);
        }
        return nullptr;
    }
};