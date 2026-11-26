#ifndef DUNGEON_HAZARD_H
#define DUNGEON_HAZARD_H

#include <cstdint>

// Tipo de trampa de mazmorra. Viaja en `EntityDTO::subType` dentro del snapshot.
enum class DungeonTrapType : uint8_t { SPIKES, FLAME_DOWN, FLAME_RIGHT, FLAME_UP, FLAME_LEFT };

// Fase de la trampa. Viaja en `EntityDTO::state` dentro del snapshot.
enum class DungeonTrapState : uint8_t { INACTIVE, WARNING, ACTIVE };

#endif  // DUNGEON_HAZARD_H
