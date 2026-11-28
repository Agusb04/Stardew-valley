#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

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
    DUNGEON_OBJECTS
};

std::string spriteCategoryName(SpriteCategory category);

struct SpriteDefinition {
    std::string id;
    std::string name;
    SpriteCategory category;

    std::string sheet;
    int sourceX;
    int sourceY;
    int sourceWidth;
    int sourceHeight;

    int repeatX = 1;
    int repeatY = 1;

    int widthCells;
    int heightCells;

    int doorCellX = -1;
    int doorCellY = -1;

    bool hasDoor() const { return doorCellX >= 0 && doorCellY >= 0; }

    bool leadsToBuilding = false;

    std::optional<MarkerType> createsMarker;
    std::optional<NpcType> npcType;

    bool isCabin = false;
};

const std::vector<SpriteDefinition>& allSprites();

const SpriteDefinition* findSprite(const std::string& id);
