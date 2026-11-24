#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "common/constants/model/MapZone.h"
#include "common/map/MapData.h"

// El catálogo de zonas del mundo: un solo lugar con todo lo que se sabe de cada una (cómo se llama
// en el archivo, cómo se muestra, de qué tipo es y qué tamaño tiene al crear un mundo nuevo). Así
// el serializador, el validador y el editor no repiten cada uno su propia lista de zonas.

// Exterior: se camina y se coloca en el mapa mundi. Interior: se entra por una puerta.
enum class ZoneKind : uint8_t { OUTDOOR, INTERIOR };

struct ZoneInfo {
    MapZone type;
    const char* tomlKey;   // nombre de la tabla en el archivo, por ejemplo "pierreLand"
    const char* enumName;  // nombre del valor de MapZone, por ejemplo "PIERRE_LAND"
    const char* label;     // cómo se nombra en los mensajes, en minúsculas y sin artículo
    ZoneKind kind;
    int32_t defaultWidth;  // tamaño al crear un mundo nuevo, en celdas
    int32_t defaultHeight;
    std::optional<NpcType> shopOwner;  // solo en los 4 interiores de comerciante
    // En una zona exterior con edificio: la zona interior a la que se entra. Vacío en DUNGEON_LAND,
    // que no tiene edificio sino la entrada a la mazmorra.
    std::optional<MapZone> building;
};

// Las 13 zonas que no son la mazmorra, con las exteriores primero. La mazmorra son 10 zonas más
// (una por nivel) y no está en el catálogo.
const std::vector<ZoneInfo>& zoneCatalog();

// La entrada del catálogo de esa zona, o nullptr para DUNGEON y TOWN_MARKET (que el editor no usa).
const ZoneInfo* findZoneInfo(MapZone type);

// Nombre del valor de MapZone ("FARM", "DUNGEON", "TOWN_MARKET"...), tal como se escribe en el
// archivo de mundo, y su camino inverso (vacío si el texto no es de ninguna zona).
std::string mapZoneName(MapZone type);
std::optional<MapZone> mapZoneFromName(const std::string& name);

// Nombre de una zona para los mensajes, por ejemplo "granja" o "mazmorra nivel 3".
std::string zoneLabel(MapZone type, uint8_t level);
