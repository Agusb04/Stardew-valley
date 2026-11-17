#include "common/map/MapValidator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/SpriteCatalog.h"

namespace {

using Errors = std::vector<std::string>;

// Una zona del mapa junto con el nombre que se usa para nombrarla en los mensajes.
struct NamedZone {
    const Zone* zone;
    std::string label;
};

std::string markerTypeName(MarkerType type) {
    switch (type) {
        case MarkerType::CABIN:
            return "CABAÑA";
        case MarkerType::BED:
            return "CAMA";
        case MarkerType::NPC:
            return "COMERCIANTE";
        case MarkerType::DOOR:
            return "PUERTA";
        case MarkerType::STAIRS:
            return "ESCALERA";
    }
    return "?";
}

std::string npcName(NpcType npc) {
    switch (npc) {
        case NpcType::MARNIE:
            return "MARNIE";
        case NpcType::CLINT:
            return "CLINT";
        case NpcType::PIERRE:
            return "PIERRE";
        case NpcType::ROBIN:
            return "ROBIN";
    }
    return "?";
}

// Nombre de una zona por su tipo y nivel, igual que en los mensajes ("granja", "mazmorra nivel 3").
std::string zoneLabel(MapZone type, uint8_t level) {
    switch (type) {
        case MapZone::FARM:
            return "granja";
        case MapZone::CABIN:
            return "cabaña";
        case MapZone::TOWN_MARKET:
            return "mercado";
        case MapZone::COMMUNITY_CENTER:
            return "centro comunitario";
        case MapZone::DUNGEON:
            return "mazmorra nivel " + std::to_string(level);
    }
    return "?";
}

std::vector<NamedZone> allZones(const WorldMap& map) {
    std::vector<NamedZone> zones = {{&map.farm, "granja"},
                                    {&map.cabin, "cabaña"},
                                    {&map.townMarket, "mercado"},
                                    {&map.communityCenter, "centro comunitario"}};
    for (std::size_t i = 0; i < map.dungeon.size(); ++i) {
        zones.push_back({&map.dungeon[i], "mazmorra nivel " + std::to_string(i + 1)});
    }
    return zones;
}

std::string markerContext(const Marker& marker, std::size_t index, const std::string& label) {
    return "el marcador " + std::to_string(index + 1) + " (" + markerTypeName(marker.type) +
           ") de '" + label + "'";
}

bool isLink(const Marker& marker) {
    return marker.type == MarkerType::DOOR || marker.type == MarkerType::STAIRS;
}

bool layerSizeIsOk(const Zone& zone) {
    const auto expected =
            static_cast<std::size_t>(zone.width) * static_cast<std::size_t>(zone.height);
    return zone.width > 0 && zone.height > 0 && zone.ground.cells.size() == expected &&
           zone.objects.cells.size() == expected && zone.collision.cells.size() == expected;
}

// Celda dentro de la zona y con collision en 0. Si las capas no miden lo que dice la zona devuelve
// false en vez de leer fuera del vector (ese problema ya se informa por separado).
bool isWalkable(const Zone& zone, int32_t x, int32_t y) {
    if (!layerSizeIsOk(zone) || x < 0 || y < 0 || x >= zone.width || y >= zone.height) {
        return false;
    }
    return zone.collision.cells[zone.index(x, y)] == 0;
}

// ---------------------------------------------------------------------------------------------
// Forma de cada zona: capas y marcadores
// ---------------------------------------------------------------------------------------------

void checkLayers(const Zone& zone, const std::string& label, Errors& errors) {
    if (zone.width <= 0 || zone.height <= 0) {
        errors.push_back("La zona '" + label + "' debe medir al menos 1x1");
        return;
    }
    const auto expected =
            static_cast<std::size_t>(zone.width) * static_cast<std::size_t>(zone.height);
    const std::pair<const char*, const Layer*> layers[] = {
            {"ground", &zone.ground}, {"objects", &zone.objects}, {"collision", &zone.collision}};
    for (const auto& [name, layer]: layers) {
        if (layer->cells.size() != expected) {
            errors.push_back("La capa '" + std::string(name) + "' de la zona '" + label +
                             "' tiene " + std::to_string(layer->cells.size()) +
                             " celdas y se esperaban " + std::to_string(expected));
        }
    }
    // Un solo mensaje por zona alcanza.
    if (std::any_of(zone.collision.cells.begin(), zone.collision.cells.end(),
                    [](uint16_t cell) { return cell > 1; })) {
        errors.push_back("La capa 'collision' de la zona '" + label + "' solo puede tener 0 y 1");
    }
}

void checkMarkers(const Zone& zone, const std::string& label, Errors& errors) {
    for (std::size_t i = 0; i < zone.markers.size(); ++i) {
        const Marker& marker = zone.markers[i];
        const std::string context = markerContext(marker, i, label);

        if (marker.x < 0 || marker.y < 0 || marker.x >= zone.width || marker.y >= zone.height) {
            errors.push_back(context + " está fuera de la zona");
        }
        if (isLink(marker) && !marker.destination.has_value()) {
            errors.push_back(context + " no tiene destino");
        }
        if (!isLink(marker) && marker.destination.has_value()) {
            errors.push_back(context + " tiene destino y no es una puerta ni una escalera");
        }
        if (marker.type == MarkerType::NPC && !marker.npc.has_value()) {
            errors.push_back(context + " no tiene npc");
        }
        if (marker.type != MarkerType::NPC && marker.npc.has_value()) {
            errors.push_back(context + " tiene npc y no es de tipo NPC");
        }
    }
}

// Revisa los objetos grandes (sprites) de una zona: que existan en la tabla de sprites y que
// entren dentro de la zona.
void checkSprites(const Zone& zone, const std::string& label, Errors& errors) {
    for (std::size_t i = 0; i < zone.sprites.size(); ++i) {
        const PlacedSprite& sprite = zone.sprites[i];
        const std::string context = "el objeto " + std::to_string(i + 1) + " ('" + sprite.sprite +
                                    "') de '" + label + "'";

        if (findSprite(sprite.sprite) == nullptr) {
            errors.push_back(context + " no existe en la tabla de sprites");
        }
        if (sprite.width < 1 || sprite.height < 1) {
            errors.push_back(context + " tiene un tamaño imposible (" +
                             std::to_string(sprite.width) + " x " + std::to_string(sprite.height) +
                             ")");
            continue;  // sin tamaño no tiene sentido comprobar si entra en la zona
        }
        if (sprite.x < 0 || sprite.y < 0 || sprite.x + sprite.width > zone.width ||
            sprite.y + sprite.height > zone.height) {
            errors.push_back(context + " se sale de la zona");
        }
    }
}

// ---------------------------------------------------------------------------------------------
// Puertas y escaleras: destinos y vuelta
// ---------------------------------------------------------------------------------------------

// El marcador `m`, que está en la zona `target`, es por donde se vuelve de un viaje que salió de
// `from` (zona y nivel). Los niveles tienen que coincidir, salvo al salir de la mazmorra: la salida
// de cualquier nivel llega a la puerta de entrada de la mazmorra.
bool isReturnMarker(const Marker& m, const Zone& from, uint8_t fromLevel, const Zone& target) {
    if (!isLink(m) || !m.destination.has_value() || m.destination->zone != from.type) {
        return false;
    }
    const bool dungeonExit = from.type == MapZone::DUNGEON && target.type != MapZone::DUNGEON;
    return dungeonExit || m.destination->level == fromLevel;
}

void checkLink(const WorldMap& map, const Zone& from, uint8_t fromLevel,
               const std::string& fromLabel, const Marker& marker, const std::string& context,
               Errors& errors) {
    const Destination& destination = *marker.destination;
    const std::string targetLabel = zoneLabel(destination.zone, destination.level);

    const Zone* target = map.findZone(destination.zone, destination.level);
    if (target == nullptr) {
        errors.push_back(context + " lleva a '" + targetLabel + "', que no existe");
        return;
    }
    if (from.type != MapZone::DUNGEON && destination.zone == MapZone::DUNGEON &&
        destination.level != DUNGEON_MIN_LEVEL) {
        errors.push_back(context + " entra a la mazmorra por el nivel " +
                         std::to_string(destination.level) + " y se entra siempre por el nivel 1");
    }

    bool comesBack = false;
    for (std::size_t i = 0; i < target->markers.size(); ++i) {
        const Marker& back = target->markers[i];
        if (!isReturnMarker(back, from, fromLevel, *target)) {
            continue;
        }
        comesBack = true;
        // El jugador aparece al frente (abajo) del marcador que vuelve.
        if (!isWalkable(*target, arrivalX(back), arrivalY(back))) {
            errors.push_back(context + " llega a '" + targetLabel + "' y la celda de llegada (" +
                             std::to_string(arrivalX(back)) + ", " +
                             std::to_string(arrivalY(back)) + ") no existe o está bloqueada");
        }
    }
    if (!comesBack) {
        errors.push_back(context + " lleva a '" + targetLabel + "' y de ahí no vuelve a '" +
                         fromLabel + "'");
    }
}

void checkLinks(const WorldMap& map, Errors& errors) {
    for (const NamedZone& named: allZones(map)) {
        const Zone& zone = *named.zone;
        const uint8_t level = zone.type == MapZone::DUNGEON ?
                                      static_cast<uint8_t>(&zone - map.dungeon.data() + 1) :
                                      0;
        for (std::size_t i = 0; i < zone.markers.size(); ++i) {
            const Marker& marker = zone.markers[i];
            if (isLink(marker) && marker.destination.has_value()) {
                checkLink(map, zone, level, named.label, marker,
                          markerContext(marker, i, named.label), errors);
            }
        }
    }
}

bool hasLinkTo(const Zone& zone, MapZone type, uint8_t level) {
    return std::any_of(zone.markers.begin(), zone.markers.end(), [&](const Marker& marker) {
        return isLink(marker) && marker.destination.has_value() &&
               marker.destination->zone == type && marker.destination->level == level;
    });
}

// Alguna puerta o escalera del mapa lleva a la zona dada (y nivel, si es la mazmorra).
bool isReachable(const WorldMap& map, MapZone type, uint8_t level) {
    const std::vector<NamedZone> zones = allZones(map);
    return std::any_of(zones.begin(), zones.end(), [&](const NamedZone& named) {
        // Las escaleras entre niveles de la mazmorra no cuentan como entrada a la mazmorra.
        return named.zone->type != type && hasLinkTo(*named.zone, type, level);
    });
}

// ---------------------------------------------------------------------------------------------
// Reglas del enunciado
// ---------------------------------------------------------------------------------------------

void checkDungeon(const WorldMap& map, Errors& errors) {
    if (map.dungeon.size() != DUNGEON_MAX_LEVEL) {
        errors.push_back("La mazmorra debe tener exactamente " + std::to_string(DUNGEON_MAX_LEVEL) +
                         " niveles y tiene " + std::to_string(map.dungeon.size()));
    }
    for (std::size_t i = 0; i < map.dungeon.size(); ++i) {
        const Zone& zone = map.dungeon[i];
        const auto level = static_cast<uint8_t>(i + 1);
        const std::string label = "mazmorra nivel " + std::to_string(level);

        bool hasExit = false;
        for (const Marker& marker: zone.markers) {
            if (marker.type == MarkerType::DOOR && marker.destination.has_value() &&
                marker.destination->zone != MapZone::DUNGEON) {
                hasExit = true;
            }
        }
        if (!hasExit) {
            errors.push_back("La zona '" + label +
                             "' no tiene una puerta de salida de la mazmorra");
        }
        if (level < DUNGEON_MAX_LEVEL && !hasLinkTo(zone, MapZone::DUNGEON, level + 1)) {
            errors.push_back("La zona '" + label +
                             "' no tiene escalera ni puerta al nivel siguiente");
        }
    }
    if (!isReachable(map, MapZone::DUNGEON, DUNGEON_MIN_LEVEL)) {
        errors.push_back("Ninguna puerta lleva al nivel 1 de la mazmorra");
    }
}

void checkNpcs(const WorldMap& map, Errors& errors) {
    const NpcType all[] = {NpcType::MARNIE, NpcType::CLINT, NpcType::PIERRE, NpcType::ROBIN};
    for (const NpcType wanted: all) {
        const auto count =
                std::count_if(map.townMarket.markers.begin(), map.townMarket.markers.end(),
                              [&](const Marker& marker) {
                                  return marker.type == MarkerType::NPC && marker.npc == wanted;
                              });
        if (count != 1) {
            errors.push_back("En el mercado tiene que haber exactamente un NPC " + npcName(wanted) +
                             " y hay " + std::to_string(count));
        }
    }
}

void checkFarmAndCabin(const WorldMap& map, std::size_t maxPlayers, Errors& errors) {
    const auto cabins =
            std::count_if(map.farm.markers.begin(), map.farm.markers.end(),
                          [](const Marker& marker) { return marker.type == MarkerType::CABIN; });
    if (cabins != 1) {
        errors.push_back("La granja tiene que tener exactamente un marcador de cabaña y tiene " +
                         std::to_string(cabins));
    }
    if (!hasLinkTo(map.farm, MapZone::CABIN, 0)) {
        errors.push_back("La granja no tiene una puerta a la cabaña");
    }

    // Una cama propia por jugador, cada una en su celda.
    std::set<std::pair<int32_t, int32_t>> bedCells;
    std::size_t beds = 0;
    for (const Marker& marker: map.cabin.markers) {
        if (marker.type != MarkerType::BED) {
            continue;
        }
        ++beds;
        if (!bedCells.insert({marker.x, marker.y}).second) {
            errors.push_back("Hay dos camas en la misma celda (" + std::to_string(marker.x) + ", " +
                             std::to_string(marker.y) + ") de la cabaña");
        }
    }
    if (beds < maxPlayers) {
        errors.push_back("La cabaña tiene " + std::to_string(beds) + " camas y hacen falta " +
                         std::to_string(maxPlayers) + " (una por jugador)");
    }
}

void checkReachable(const WorldMap& map, Errors& errors) {
    if (!isReachable(map, MapZone::TOWN_MARKET, 0)) {
        errors.push_back("Ninguna puerta lleva al mercado");
    }
    if (!isReachable(map, MapZone::COMMUNITY_CENTER, 0)) {
        errors.push_back("Ninguna puerta lleva al centro comunitario");
    }
}

}  // namespace

std::vector<std::string> MapValidator::validate(const WorldMap& map, std::size_t maxPlayers) {
    Errors errors;
    for (const NamedZone& named: allZones(map)) {
        checkLayers(*named.zone, named.label, errors);
        checkMarkers(*named.zone, named.label, errors);
        checkSprites(*named.zone, named.label, errors);
    }
    checkDungeon(map, errors);
    checkNpcs(map, errors);
    checkFarmAndCabin(map, maxPlayers, errors);
    checkReachable(map, errors);
    checkLinks(map, errors);
    return errors;
}
