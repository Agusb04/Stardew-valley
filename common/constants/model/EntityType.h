#ifndef ENTITY_TYPE_H
#define ENTITY_TYPE_H

#include <cstdint>

enum class EntityType : uint8_t {
    CROP,
    ANIMAL,
    ENEMY,
    ROCK,
    CHEST,
    DECORATION,
    PROJECTILE,
    DUNGEON_CHEST,
    DUNGEON_TRAP,
};

#endif  // ENTITY_TYPE_H
