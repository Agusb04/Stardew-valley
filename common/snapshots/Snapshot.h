#ifndef SNAPSHOT_H
#define SNAPSHOT_H

#include <cstdint>
#include <string>
#include <vector>

#include "ChestDTO.h"
#include "CommunityCenterDTO.h"
#include "EntityDTO.h"
#include "GroundItemDTO.h"
#include "ItemDTO.h"
#include "PlayerDTO.h"
// Clase principal que agrupa todo el estado del universo en un Tick
class Snapshot {
public:
    uint32_t tickId{
            0};  // Identificador secuencial del snapshot (para descartar paquetes desordenados)
    uint16_t dayNumber{1};  // Día actual del juego
    uint8_t hour{6};
    uint8_t minute{0};
    std::string mapId;
    bool isDayEnding{false};
    bool isGameWon{false};
    bool cheatsEnabled{true};
    CommunityCenterDTO communityCenter;

    std::vector<PlayerDTO> players;
    std::vector<EntityDTO> entities;
    std::vector<GroundItemDTO> items;
    std::vector<ChestDTO> chests;

    Snapshot() = default;
};

#endif  // SNAPSHOT_H
