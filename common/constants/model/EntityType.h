#ifndef ENTITY_TYPE_H
#define ENTITY_TYPE_H

#include <cstdint>

enum class EntityType : uint8_t {
    CROP,
    ANIMAL,
    ENEMY,
    ROCK,
    CHEST,
};

#endif  // ENTITY_TYPE_H
