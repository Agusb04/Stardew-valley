#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"

enum class ZoneKind : uint8_t { OUTDOOR, INTERIOR };

struct ZoneInfo {
    MapZone type;
    const char* tomlKey;
    const char* enumName;
    const char* label;
    ZoneKind kind;
    int32_t defaultWidth;
    int32_t defaultHeight;
    std::optional<NpcType> shopOwner;

    std::optional<MapZone> building;
};

const std::vector<ZoneInfo>& zoneCatalog();

const ZoneInfo* findZoneInfo(MapZone type);

std::string mapZoneName(MapZone type);
std::optional<MapZone> mapZoneFromName(const std::string& name);

std::string zoneLabel(MapZone type, uint8_t level);
