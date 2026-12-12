#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/Direction.h"
#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"

inline constexpr int SPRITE_CELL_PIXELS = 16;

enum class SpriteCategory : uint8_t {
    BUILDINGS,
    DOORS,
    STAIRS,
    BEDS,
    TREES,
    BUSHES,
    DECORATION,
    SIGNS,
    FENCES,
    NPCS,
    DUNGEON_OBJECTS,
    TRAPS,
    FURNITURE
};

std::string spriteCategoryName(SpriteCategory category);

struct SpriteDefinition {
    std::string id;
    std::string name;
    SpriteCategory category{};

    std::string sheet;
    int sourceX = 0;
    int sourceY = 0;
    int sourceWidth = 0;
    int sourceHeight = 0;

    int repeatX = 1;
    int repeatY = 1;

    int widthCells = 0;
    int heightCells = 0;

    int doorCellX = -1;
    int doorCellY = -1;

    // Cuántas filas de abajo de la huella bloquean el paso. 0 = toda la huella (lo normal). Un
    // árbol solo bloquea el tronco (la fila de abajo): se puede caminar por detrás de las hojas.
    int blockedRows = 0;

    // Puerta de interior: la fila de abajo va sobre la pared (que ya bloquea) y la de arriba se
    // dibuja sobre el piso, que sigue libre. Se sale caminando hacia abajo, contra la pared.
    bool onWall = false;

    // Para los lanzallamas: hacia dónde tiran fuego. Un lanzallamas ocupa UNA celda y solo se puede
    // colocar sobre una celda bloqueada (una pared): el fuego sale hacia la celda de al lado en esa
    // dirección, que tiene que ser piso. No bloquea nada por sí mismo: la pared ya lo hace.
    std::optional<Direction> flameDirection;

    // Para los pinchos del suelo: una celda de piso por la que se sigue caminando (no bloquea). En
    // la mazmorra, cada pincho colocado es una trampa de pinchos en ese lugar.
    bool isSpikes = false;

    bool hasDoor() const { return doorCellX >= 0 && doorCellY >= 0; }

    bool leadsToBuilding = false;

    std::optional<MarkerType> createsMarker;
    std::optional<NpcType> npcType;

    bool isCabin = false;
};

const std::vector<SpriteDefinition>& allSprites();

const SpriteDefinition* findSprite(const std::string& id);
