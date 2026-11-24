#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/constants/model/MapZone.h"

enum class MarkerType : uint8_t { CABIN, BED, NPC, DOOR, STAIRS };

// Los 4 comerciantes del pueblo (los fija el enunciado). Un marcador NPC dice cuál es.
enum class NpcType : uint8_t { MARNIE, CLINT, PIERRE, ROBIN };

// A dónde lleva una puerta o una escalera. El nivel solo importa en la mazmorra: el resto de las
// zonas (granja, mercado, centro comunitario) es nivel 0. El jugador aparece al frente del marcador
// de la zona/nivel de destino que vuelve (ver arrivalX y arrivalY más abajo), por eso acá no se
// guarda ninguna celda.
struct Destination {
    MapZone zone;
    uint8_t level = 0;
};

struct Marker {
    MarkerType type;
    int32_t x;
    int32_t y;
    std::optional<Destination> destination;
    std::optional<NpcType> npc;  // solo en marcadores de tipo NPC
};

// La celda donde aparece el jugador al llegar a una zona por una puerta o escalera: el "frente" del
// marcador por el que vuelve, que es la celda de abajo (la misma columna, una fila más abajo). Así
// se ve en pantalla: las puertas se dibujan mirando hacia abajo. Por eso una puerta no puede estar
// en la última fila de su zona, y la celda de abajo tiene que ser caminable. La regla vive acá, en
// un solo lugar, para que el editor, el validador y el servidor usen la misma.
inline int32_t arrivalX(const Marker& marker) { return marker.x; }
inline int32_t arrivalY(const Marker& marker) { return marker.y + 1; }


// Un objeto grande colocado en una zona (un árbol, una farola, una casa...), guardado como UNA
// unidad: qué sprite es, dónde está y cuánto lugar ocupa. No son tiles sueltos: el dibujo completo
// lo da la tabla de sprites (SpriteCatalog.h) a partir del id.
struct PlacedSprite {
    std::string sprite;  // id del sprite en la tabla de sprites
    int32_t x;           // celda de arriba a la izquierda de la zona que ocupa
    int32_t y;
    int32_t width;   // cuántas celdas ocupa a lo ancho
    int32_t height;  // y a lo alto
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
    // Objetos grandes colocados en la zona. Los mapas guardados antes de que existieran no los
    // tienen (la lista queda vacía).
    std::vector<PlacedSprite> sprites;

    size_t index(int32_t x, int32_t y) const {
        return static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
    }
};

// Dónde está colocada una zona exterior en el mapa mundi: la celda de su esquina de arriba a la
// izquierda. Dos zonas exteriores que se tocan por un lado forman un mundo por el que se camina.
struct Placement {
    MapZone zone;
    int32_t x;
    int32_t y;
};

struct WorldMap {
    std::string name;
    // Las 13 zonas que no son la mazmorra, en el orden de zoneCatalog() (ZoneCatalog.h): las 7
    // exteriores y después las 6 interiores. Hay una por cada valor de MapZone del catálogo.
    std::vector<Zone> zones;
    std::vector<Zone> dungeon;  // el nivel N (desde 1) está en la posición N - 1
    // Una posición por cada zona exterior. Las zonas interiores no se colocan: se entran por
    // puerta.
    std::vector<Placement> layout;

    // La zona de ese tipo y nivel, o nullptr si no existe. Fuera de la mazmorra el nivel es 0.
    const Zone* findZone(MapZone type, uint8_t level) const {
        if (type == MapZone::DUNGEON) {
            if (level < DUNGEON_MIN_LEVEL || level > dungeon.size()) {
                return nullptr;
            }
            return &dungeon[static_cast<size_t>(level) - 1];
        }
        if (level != 0) {
            return nullptr;
        }
        for (const Zone& zone: zones) {
            // cppcheck-suppress useStlAlgorithm ; un bucle simple se entiende mejor que find_if
            if (zone.type == type) {
                return &zone;
            }
        }
        return nullptr;
    }

    Zone* findZone(MapZone type, uint8_t level) {
        return const_cast<Zone*>(std::as_const(*this).findZone(type, level));
    }

    // La posición de esa zona exterior en el mapa mundi, o nullptr si no está colocada.
    const Placement* findPlacement(MapZone type) const {
        for (const Placement& placement: layout) {
            // cppcheck-suppress useStlAlgorithm ; un bucle simple se entiende mejor que find_if
            if (placement.zone == type) {
                return &placement;
            }
        }
        return nullptr;
    }

    Placement* findPlacement(MapZone type) {
        return const_cast<Placement*>(std::as_const(*this).findPlacement(type));
    }
};
