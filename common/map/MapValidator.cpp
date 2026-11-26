#include "common/map/MapValidator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/SpriteCatalog.h"
#include "common/map/SpritePlacement.h"
#include "common/map/WorldLayout.h"
#include "common/map/ZoneCatalog.h"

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

std::vector<NamedZone> allZones(const WorldMap& map) {
    std::vector<NamedZone> zones;
    zones.reserve(map.zones.size() + map.dungeon.size());
    std::transform(map.zones.begin(), map.zones.end(), std::back_inserter(zones),
                   [](const Zone& zone) -> NamedZone { return {&zone, zoneLabel(zone.type, 0)}; });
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

        const SpriteDefinition* definition = findSprite(sprite.sprite);
        if (definition == nullptr) {
            errors.push_back(context + " no existe en la tabla de sprites");
        } else if (definition->flameDirection.has_value() &&
                   zone.collision.cells.size() == static_cast<std::size_t>(zone.width) *
                                                          static_cast<std::size_t>(zone.height)) {
            // Un lanzallamas va sobre una pared y tira fuego sobre un piso libre.
            const bool inside = sprite.x >= 0 && sprite.y >= 0 && sprite.x < zone.width &&
                                sprite.y < zone.height;
            if (inside && zone.collision.cells[zone.index(sprite.x, sprite.y)] == 0) {
                errors.push_back(context + " no está sobre una pared");
            }
            const auto [targetX, targetY] = flameTargetCell(*definition, sprite.x, sprite.y);
            const bool targetInside =
                    targetX >= 0 && targetY >= 0 && targetX < zone.width && targetY < zone.height;
            if (!targetInside || zone.collision.cells[zone.index(targetX, targetY)] != 0) {
                errors.push_back(context + " no tiene piso libre adelante");
            }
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
        if (!isWalkableCell(*target, arrivalX(back), arrivalY(back))) {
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

        // Los niveles se recorren de izquierda a derecha: se entra por la escalera de la izquierda,
        // que vuelve al nivel anterior (en el nivel 1, a la zona de la mazmorra), y se sigue por la
        // escalera de la derecha. No hay otras puertas.
        const bool hasWayBack = level == DUNGEON_MIN_LEVEL ?
                                        hasLinkTo(zone, MapZone::DUNGEON_LAND, 0) :
                                        hasLinkTo(zone, MapZone::DUNGEON, level - 1);
        if (!hasWayBack) {
            errors.push_back("La zona '" + label +
                             "' no tiene la escalera por la que se vuelve (por donde se entra)");
        }
        if (level < DUNGEON_MAX_LEVEL && !hasLinkTo(zone, MapZone::DUNGEON, level + 1)) {
            errors.push_back("La zona '" + label +
                             "' no tiene escalera ni puerta al nivel siguiente");
        }
    }
}

// Cada comerciante está en su cabaña (el interior de su zona): exactamente uno, y el que le toca.
void checkNpcs(const WorldMap& map, Errors& errors) {
    for (const ZoneInfo& info: zoneCatalog()) {
        const Zone* shop = map.findZone(info.type, 0);
        if (!info.shopOwner.has_value() || shop == nullptr) {
            continue;
        }
        const NpcType wanted = *info.shopOwner;
        const auto count = std::count_if(
                shop->markers.begin(), shop->markers.end(), [&](const Marker& marker) {
                    return marker.type == MarkerType::NPC && marker.npc == wanted;
                });
        if (count != 1) {
            errors.push_back("En la '" + std::string(info.label) +
                             "' tiene que haber exactamente un NPC " + npcName(wanted) + " y hay " +
                             std::to_string(count));
        }
    }
}

void checkCabinBeds(const WorldMap& map, std::size_t maxPlayers, Errors& errors) {
    const Zone* cabin = map.findZone(MapZone::CABIN, 0);
    if (cabin == nullptr) {
        return;  // que falte la zona se informa por separado
    }

    // Una cama propia por jugador, cada una en su celda.
    std::set<std::pair<int32_t, int32_t>> bedCells;
    std::size_t beds = 0;
    for (const Marker& marker: cabin->markers) {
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

// ---------------------------------------------------------------------------------------------
// El mapa mundi: zonas, posiciones, bordes, edificios y puertas
// ---------------------------------------------------------------------------------------------

bool isOutdoor(MapZone type) {
    const ZoneInfo* info = findZoneInfo(type);
    return info != nullptr && info->kind == ZoneKind::OUTDOOR;
}

// Están todas las zonas del catálogo, cada una una sola vez, y no hay zonas de otro tipo.
void checkZonesPresent(const WorldMap& map, Errors& errors) {
    for (const ZoneInfo& info: zoneCatalog()) {
        const auto count = std::count_if(map.zones.begin(), map.zones.end(),
                                         [&](const Zone& zone) { return zone.type == info.type; });
        if (count == 0) {
            errors.push_back("Falta la zona '" + std::string(info.label) + "'");
        } else if (count > 1) {
            errors.push_back("La zona '" + std::string(info.label) + "' está " +
                             std::to_string(count) + " veces");
        }
    }
    for (const Zone& zone: map.zones) {
        if (findZoneInfo(zone.type) == nullptr) {
            errors.push_back("La zona '" + zone.name + "' es de un tipo que el mundo no usa");
        }
    }
}

// Las zonas exteriores están colocadas una vez, las interiores no, ninguna tiene posición negativa
// y no se superponen.
void checkLayout(const WorldMap& map, Errors& errors) {
    for (const ZoneInfo& info: zoneCatalog()) {
        const auto count = std::count_if(
                map.layout.begin(), map.layout.end(),
                [&](const Placement& placement) { return placement.zone == info.type; });
        const std::string label = info.label;
        if (info.kind == ZoneKind::OUTDOOR) {
            if (count == 0) {
                errors.push_back("La zona '" + label + "' no está colocada en el mapa mundi");
            } else if (count > 1) {
                errors.push_back("La zona '" + label + "' está colocada " + std::to_string(count) +
                                 " veces en el mapa mundi");
            }
        } else if (count > 0) {
            errors.push_back("La zona '" + label +
                             "' es un interior: se entra por una puerta y no se coloca en el mapa "
                             "mundi");
        }
    }
    for (const Placement& placement: map.layout) {
        if (findZoneInfo(placement.zone) == nullptr) {
            errors.push_back("El mapa mundi coloca una zona que no existe");
        } else if (placement.x < 0 || placement.y < 0) {
            errors.push_back("La zona '" + zoneLabel(placement.zone, 0) +
                             "' tiene una posición negativa (" + std::to_string(placement.x) +
                             ", " + std::to_string(placement.y) + ")");
        }
    }

    const std::vector<ZoneInfo>& catalog = zoneCatalog();
    for (std::size_t i = 0; i < catalog.size(); ++i) {
        for (std::size_t j = i + 1; j < catalog.size(); ++j) {
            const std::optional<WorldRect> a = placedRect(map, catalog[i].type);
            const std::optional<WorldRect> b = placedRect(map, catalog[j].type);
            if (!a.has_value() || !b.has_value() || catalog[i].kind != ZoneKind::OUTDOOR ||
                catalog[j].kind != ZoneKind::OUTDOOR) {
                continue;
            }
            if (a->x < b->x + b->width && b->x < a->x + a->width && a->y < b->y + b->height &&
                b->y < a->y + a->height) {
                errors.push_back("'" + std::string(catalog[i].label) + "' y '" + catalog[j].label +
                                 "' se superponen en el mapa mundi");
            }
        }
    }
}

// En el lado que comparten dos zonas, las celdas enfrentadas tienen que coincidir: si de un lado se
// puede caminar, del otro también (si no, el jugador saldría de una zona hacia la nada).
void checkSeams(const WorldMap& map, Errors& errors) {
    for (const Seam& seam: findSeams(map)) {
        if (seam.mismatches > 0) {
            errors.push_back("El borde entre '" + zoneLabel(seam.first, 0) + "' y '" +
                             zoneLabel(seam.second, 0) + "' no coincide en " +
                             std::to_string(seam.mismatches) + " celdas");
        }
    }
}

// Cada zona exterior con edificio tiene un solo marcador de edificio y la puerta a su interior; la
// zona de la mazmorra tiene la puerta al nivel 1.
void checkBuildings(const WorldMap& map, Errors& errors) {
    for (const ZoneInfo& info: zoneCatalog()) {
        const Zone* zone = map.findZone(info.type, 0);
        if (info.kind != ZoneKind::OUTDOOR || zone == nullptr) {
            continue;
        }
        const std::string label = info.label;
        if (info.building.has_value()) {
            const auto buildings = std::count_if(
                    zone->markers.begin(), zone->markers.end(),
                    [](const Marker& marker) { return marker.type == MarkerType::CABIN; });
            if (buildings != 1) {
                errors.push_back("La zona '" + label +
                                 "' tiene que tener exactamente un marcador de edificio y tiene " +
                                 std::to_string(buildings));
            }
            if (!hasLinkTo(*zone, *info.building, 0)) {
                errors.push_back("La zona '" + label + "' no tiene una puerta a su edificio ('" +
                                 zoneLabel(*info.building, 0) + "')");
            }
        } else if (!hasLinkTo(*zone, MapZone::DUNGEON, DUNGEON_MIN_LEVEL)) {
            errors.push_back("La zona '" + label +
                             "' no tiene la puerta al nivel 1 de la mazmorra");
        }
    }
}

// Las puertas solo unen lo que corresponde: un exterior con su interior, un interior con su
// exterior, y la mazmorra con sus niveles y con su zona. Entre zonas exteriores no hay puertas.
void checkDoorKinds(const WorldMap& map, Errors& errors) {
    for (const NamedZone& named: allZones(map)) {
        const Zone& zone = *named.zone;
        const ZoneInfo* info = findZoneInfo(zone.type);
        for (std::size_t i = 0; i < zone.markers.size(); ++i) {
            const Marker& marker = zone.markers[i];
            if (marker.type != MarkerType::DOOR || !marker.destination.has_value()) {
                continue;
            }
            const MapZone to = marker.destination->zone;
            const std::string context = markerContext(marker, i, named.label);
            const std::string target = zoneLabel(to, marker.destination->level);

            if (zone.type == MapZone::DUNGEON) {
                if (to != MapZone::DUNGEON && to != MapZone::DUNGEON_LAND) {
                    errors.push_back(context + " lleva a '" + target +
                                     "': desde la mazmorra solo se va a otro nivel o a la zona de "
                                     "la mazmorra");
                }
            } else if (info != nullptr && info->kind == ZoneKind::OUTDOOR) {
                const MapZone expected = info->building.value_or(MapZone::DUNGEON);
                if (isOutdoor(to)) {
                    errors.push_back(context + " lleva a '" + target +
                                     "': entre zonas exteriores se camina, no hay puertas");
                } else if (to != expected) {
                    errors.push_back(context + " lleva a '" + target +
                                     "' y tendría que entrar a '" + zoneLabel(expected, 0) + "'");
                }
            } else if (info != nullptr) {
                // Un interior: sale a la zona exterior cuyo edificio es este interior.
                for (const ZoneInfo& outdoor: zoneCatalog()) {
                    if (outdoor.building == zone.type && outdoor.type != to) {
                        errors.push_back(context + " lleva a '" + target +
                                         "' y tendría que salir a '" + outdoor.label + "'");
                    }
                }
            }
        }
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
    checkZonesPresent(map, errors);
    checkLayout(map, errors);
    checkSeams(map, errors);
    checkDungeon(map, errors);
    checkBuildings(map, errors);
    checkNpcs(map, errors);
    checkCabinBeds(map, maxPlayers, errors);
    checkDoorKinds(map, errors);
    checkLinks(map, errors);
    return errors;
}
