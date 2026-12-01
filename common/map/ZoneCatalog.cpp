#include "common/map/ZoneCatalog.h"

#include <algorithm>
#include <string>
#include <vector>

namespace {
constexpr int32_t FARM_SIZE = 62;
constexpr int32_t LAND_SIZE = 40;
constexpr int32_t SHOP_WIDTH = 16;
constexpr int32_t SHOP_HEIGHT = 12;
constexpr int32_t COMMUNITY_CENTER_SIZE = 38;

std::vector<ZoneInfo> makeCatalog() {
    const ZoneKind outdoor = ZoneKind::OUTDOOR;
    const ZoneKind interior = ZoneKind::INTERIOR;
    const std::optional<NpcType> noOwner;
    const std::optional<MapZone> noBuilding;

    return {
            {MapZone::FARM, "farm", "FARM", "granja", outdoor, FARM_SIZE, FARM_SIZE, noOwner,
             MapZone::CABIN},
            {MapZone::PIERRE_LAND, "pierreLand", "PIERRE_LAND", "zona de Pierre", outdoor,
             LAND_SIZE, LAND_SIZE, noOwner, MapZone::PIERRE_SHOP},
            {MapZone::CLINT_LAND, "clintLand", "CLINT_LAND", "zona de Clint", outdoor, LAND_SIZE,
             LAND_SIZE, noOwner, MapZone::CLINT_SHOP},
            {MapZone::MARNIE_LAND, "marnieLand", "MARNIE_LAND", "zona de Marnie", outdoor,
             LAND_SIZE, LAND_SIZE, noOwner, MapZone::MARNIE_SHOP},
            {MapZone::ROBIN_LAND, "robinLand", "ROBIN_LAND", "zona de Robin", outdoor, LAND_SIZE,
             LAND_SIZE, noOwner, MapZone::ROBIN_SHOP},
            {MapZone::COMMUNITY_CENTER_LAND, "communityCenterLand", "COMMUNITY_CENTER_LAND",
             "zona del centro comunitario", outdoor, LAND_SIZE, LAND_SIZE, noOwner,
             MapZone::COMMUNITY_CENTER},
            {MapZone::DUNGEON_LAND, "dungeonLand", "DUNGEON_LAND", "zona de la mazmorra", outdoor,
             LAND_SIZE, LAND_SIZE, noOwner, noBuilding},

            {MapZone::CABIN, "cabin", "CABIN", "cabaña del jugador", interior, SHOP_WIDTH,
             SHOP_HEIGHT, noOwner, noBuilding},
            {MapZone::PIERRE_SHOP, "pierreShop", "PIERRE_SHOP", "cabaña de Pierre", interior,
             SHOP_WIDTH, SHOP_HEIGHT, NpcType::PIERRE, noBuilding},
            {MapZone::CLINT_SHOP, "clintShop", "CLINT_SHOP", "cabaña de Clint", interior,
             SHOP_WIDTH, SHOP_HEIGHT, NpcType::CLINT, noBuilding},
            {MapZone::MARNIE_SHOP, "marnieShop", "MARNIE_SHOP", "cabaña de Marnie", interior,
             SHOP_WIDTH, SHOP_HEIGHT, NpcType::MARNIE, noBuilding},
            {MapZone::ROBIN_SHOP, "robinShop", "ROBIN_SHOP", "cabaña de Robin", interior,
             SHOP_WIDTH, SHOP_HEIGHT, NpcType::ROBIN, noBuilding},
            {MapZone::COMMUNITY_CENTER, "communityCenter", "COMMUNITY_CENTER", "centro comunitario",
             interior, COMMUNITY_CENTER_SIZE, COMMUNITY_CENTER_SIZE, noOwner, noBuilding},
    };
}
}  // namespace

const std::vector<ZoneInfo>& zoneCatalog() {
    static const std::vector<ZoneInfo> catalog = makeCatalog();
    return catalog;
}

const ZoneInfo* findZoneInfo(MapZone type) {
    const std::vector<ZoneInfo>& catalog = zoneCatalog();
    const auto found = std::find_if(catalog.begin(), catalog.end(),
                                    [type](const ZoneInfo& info) { return info.type == type; });
    return found == catalog.end() ? nullptr : &*found;
}

int32_t arrivalStep(MapZone zone) {
    const ZoneInfo* info = findZoneInfo(zone);
    return info != nullptr && info->kind == ZoneKind::INTERIOR ? -1 : 1;
}

int32_t arrivalY(MapZone zone, const Marker& marker) {
    // Solo las puertas y escaleras cambian de lado; las camas y demás siguen mirando hacia abajo.
    const bool isPortal = marker.type == MarkerType::DOOR || marker.type == MarkerType::STAIRS;
    return marker.y + (isPortal ? arrivalStep(zone) : 1);
}

std::string mapZoneName(MapZone type) {
    if (const ZoneInfo* info = findZoneInfo(type)) {
        return info->enumName;
    }
    return type == MapZone::DUNGEON ? "DUNGEON" : "TOWN_MARKET";
}

std::optional<MapZone> mapZoneFromName(const std::string& name) {
    const auto& catalog = zoneCatalog();
    const auto it = std::find_if(catalog.begin(), catalog.end(),
                                 [&name](const ZoneInfo& info) { return name == info.enumName; });
    if (it != catalog.end()) {
        return it->type;
    }
    if (name == "DUNGEON") {
        return MapZone::DUNGEON;
    }
    if (name == "TOWN_MARKET") {
        return MapZone::TOWN_MARKET;
    }
    return std::nullopt;
}

std::string zoneLabel(MapZone type, uint8_t level) {
    if (type == MapZone::DUNGEON) {
        return "mazmorra nivel " + std::to_string(level);
    }
    if (const ZoneInfo* info = findZoneInfo(type)) {
        return info->label;
    }
    return "mercado";
}
