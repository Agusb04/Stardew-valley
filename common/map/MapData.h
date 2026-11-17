#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/MapZone.h"

enum class MarkerType : uint8_t { CABIN, BED, NPC, DOOR, STAIRS };

// A dónde lleva una puerta o una escalera. El nivel solo importa en la mazmorra: el resto de las
// zonas (granja, mercado, centro comunitario) es nivel 0. El jugador aparece al lado del marcador
// de la zona/nivel de destino que vuelve (celda x + 1), por eso acá no se guarda ninguna celda.
struct Destination {
    MapZone zone;
    uint8_t level = 0;
};

struct Marker {
    MarkerType type;
    int32_t x;
    int32_t y;
    std::optional<Destination> destination;
};


struct Layer {
    std::vector<uint16_t> cells;  // width * height elementos (el tamaño lo define Zone)
};

struct Zone {
    std::string name;
    MapZone type;
    int32_t width;
    int32_t height;
    Layer ground;     // índice de tile del suelo (0 = vacío)
    Layer objects;    // índice de tile de los objetos encima del suelo (0 = vacío)
    Layer collision;  // 0 = caminable, 1 = bloqueado
    std::vector<Marker> markers;

    size_t index(int32_t x, int32_t y) const {
        return static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
    }
};

struct WorldMap {
    std::string name;
    Zone farm;
    Zone cabin;  // interior de la cabaña
    Zone townMarket;
    Zone communityCenter;
    std::vector<Zone> dungeon;  // el nivel N (desde 1) está en la posición N - 1
};
