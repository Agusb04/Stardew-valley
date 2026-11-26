#ifndef DUNGEON_HAZARD_H
#define DUNGEON_HAZARD_H
#pragma once

#include <cstdint>

// Trampas de mazmorra. El orden de los valores viaja en el snapshot (subType/state), así que
// coincide con lo que interpreta EntityRenderer.
enum class DungeonTrapType : uint8_t { SPIKES = 0, FLAME_DOWN = 1, FLAME_RIGHT = 2 };

enum class DungeonTrapState : uint8_t { INACTIVE = 0, WARNING = 1, ACTIVE = 2 };

#endif  // DUNGEON_HAZARD_H
