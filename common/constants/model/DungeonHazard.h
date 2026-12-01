#ifndef DUNGEON_HAZARD_H
#define DUNGEON_HAZARD_H
#pragma once

#include <cstdint>

// Viajan en EntityDTO::subType / EntityDTO::state. La numeración explícita es obligatoria:
// el snapshot la castea a uint8_t y el render la interpreta.
enum class DungeonTrapType : uint8_t {
    SPIKES = 0,
    FLAME_DOWN = 1,
    FLAME_RIGHT = 2,
    FLAME_UP = 3,
    FLAME_LEFT = 4
};

enum class DungeonTrapState : uint8_t { INACTIVE = 0, WARNING = 1, ACTIVE = 2 };

#endif  // DUNGEON_HAZARD_H
