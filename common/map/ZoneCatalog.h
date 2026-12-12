#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"

enum class ZoneKind : uint8_t { OUTDOOR, INTERIOR };

struct ZoneInfo {
    MapZone type{};
    const char* tomlKey = nullptr;
    const char* enumName = nullptr;
    const char* label = nullptr;
    ZoneKind kind{};
    int32_t defaultWidth = 0;
    int32_t defaultHeight = 0;
    std::optional<NpcType> shopOwner;

    std::optional<MapZone> building;
};

const std::vector<ZoneInfo>& zoneCatalog();

const ZoneInfo* findZoneInfo(MapZone type);

// Hacia dónde da la puerta de una zona: en el exterior se sale hacia abajo (+1, frente a la
// fachada); en un interior la puerta está en la pared de abajo y se sale hacia arriba (-1).
int32_t arrivalStep(MapZone zone);
int32_t arrivalY(MapZone zone, const Marker& marker);

std::string mapZoneName(MapZone type);
std::optional<MapZone> mapZoneFromName(const std::string& name);

std::string zoneLabel(MapZone type, uint8_t level);
