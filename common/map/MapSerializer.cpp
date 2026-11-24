#include "common/map/MapSerializer.h"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include "common/map/ZoneCatalog.h"
#include <toml++/toml.hpp>

namespace {

// ---------------------------------------------------------------------------------------------
// Conversiones entre enums y texto
// ---------------------------------------------------------------------------------------------

// Las conversiones de texto a enum fallan con un mensaje claro ante un texto desconocido: un
// error de tipeo en un archivo de mapa no debe pasar en silencio.
MarkerType markerTypeFromString(const std::string& text) {
    if (text == "CABIN") {
        return MarkerType::CABIN;
    }
    if (text == "BED") {
        return MarkerType::BED;
    }
    if (text == "NPC") {
        return MarkerType::NPC;
    }
    if (text == "DOOR") {
        return MarkerType::DOOR;
    }
    if (text == "STAIRS") {
        return MarkerType::STAIRS;
    }
    throw std::runtime_error("Tipo de marcador desconocido: " + text);
}

// Sin default en el switch: si se agrega un valor al enum, el compilador avisa que falta el caso.
std::string markerTypeToString(MarkerType type) {
    switch (type) {
        case MarkerType::CABIN:
            return "CABIN";
        case MarkerType::BED:
            return "BED";
        case MarkerType::NPC:
            return "NPC";
        case MarkerType::DOOR:
            return "DOOR";
        case MarkerType::STAIRS:
            return "STAIRS";
    }
    throw std::runtime_error("Tipo de marcador inválido");
}

NpcType npcTypeFromString(const std::string& text) {
    if (text == "MARNIE") {
        return NpcType::MARNIE;
    }
    if (text == "CLINT") {
        return NpcType::CLINT;
    }
    if (text == "PIERRE") {
        return NpcType::PIERRE;
    }
    if (text == "ROBIN") {
        return NpcType::ROBIN;
    }
    throw std::runtime_error("NPC desconocido: " + text);
}

std::string npcTypeToString(NpcType npc) {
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
    throw std::runtime_error("NPC inválido");
}

// Los nombres de las zonas salen del catálogo (ZoneCatalog.h), que es el único que los conoce.
MapZone mapZoneFromString(const std::string& text) {
    const std::optional<MapZone> zone = mapZoneFromName(text);
    if (!zone.has_value()) {
        throw std::runtime_error("Zona desconocida: " + text);
    }
    return *zone;
}

std::string mapZoneToString(MapZone zone) { return mapZoneName(zone); }

// ---------------------------------------------------------------------------------------------
// Lectura (load)
// ---------------------------------------------------------------------------------------------

// Lee una capa (ground, objects o collision) de la tabla de una zona.
// expectedCells es width * height de la zona.
Layer readLayer(const toml::table& zone, const std::string& key, const std::string& zoneName,
                std::size_t expectedCells) {
    // 1. La clave tiene que existir y ser una lista.
    const toml::array* values = zone[key].as_array();
    if (values == nullptr) {
        throw std::runtime_error("La zona '" + zoneName + "' no tiene la lista '" + key + "'");
    }

    // 2. La lista tiene que tener width * height elementos.
    if (values->size() != expectedCells) {
        throw std::runtime_error("La lista '" + key + "' de la zona '" + zoneName + "' tiene " +
                                 std::to_string(values->size()) + " elementos y se esperaban " +
                                 std::to_string(expectedCells));
    }

    // 3. Cada elemento tiene que ser un entero entre 0 y 65535.
    Layer layer;
    for (const toml::node& value: *values) {
        const toml::value<std::int64_t>* integer = value.as_integer();
        if (integer == nullptr) {
            throw std::runtime_error("La lista '" + key + "' de la zona '" + zoneName +
                                     "' tiene un valor que no es un entero");
        }

        const std::int64_t number = integer->get();
        if (number < 0 || number > std::numeric_limits<std::uint16_t>::max()) {
            throw std::runtime_error("La lista '" + key + "' de la zona '" + zoneName +
                                     "' tiene un valor fuera del rango 0 a 65535");
        }
        layer.cells.push_back(static_cast<std::uint16_t>(number));
    }
    return layer;
}

// Lee un entero de la tabla y comprueba que esté entre min y max (inclusive).
// context dice dónde está el dato, para armar el mensaje de error.
std::int64_t requireInteger(const toml::table& table, const std::string& key, std::int64_t min,
                            std::int64_t max, const std::string& context) {
    const toml::value<std::int64_t>* integer = table[key].as_integer();
    if (integer == nullptr) {
        throw std::runtime_error("Falta '" + key + "' o no es un entero en " + context);
    }

    const std::int64_t number = integer->get();
    if (number < min || number > max) {
        throw std::runtime_error("'" + key + "' debe estar entre " + std::to_string(min) + " y " +
                                 std::to_string(max) + " en " + context);
    }
    return number;
}

std::string requireString(const toml::table& table, const std::string& key,
                          const std::string& context) {
    const toml::value<std::string>* text = table[key].as_string();
    if (text == nullptr) {
        throw std::runtime_error("Falta '" + key + "' o no es un texto en " + context);
    }
    return text->get();
}

const toml::table& requireTable(const toml::table& root, const std::string& key) {
    const toml::table* table = root[key].as_table();
    if (table == nullptr) {
        throw std::runtime_error("Falta la tabla [" + key + "]");
    }
    return *table;
}

// El destino es opcional: si el marcador no tiene "destination" devuelve std::nullopt.
// Si lo tiene, tienen que estar los dos datos (zone y level).
std::optional<Destination> readDestination(const toml::table& marker, const std::string& context) {
    const toml::node* node = marker.get("destination");
    if (node == nullptr) {
        return std::nullopt;
    }

    const toml::table* table = node->as_table();
    if (table == nullptr) {
        throw std::runtime_error("'destination' debe ser { zone = ..., level = ... } en " +
                                 context);
    }

    Destination destination{};
    destination.zone = mapZoneFromString(requireString(*table, "zone", context));
    destination.level = static_cast<std::uint8_t>(
            requireInteger(*table, "level", 0, std::numeric_limits<std::uint8_t>::max(), context));
    return destination;
}

// Lee un marcador de la lista [[zona.markers]]. index es la posición dentro de la lista, y sirve
// solo para decir en qué marcador está el error (empieza a contar desde 1).
Marker readMarker(const toml::table& table, const std::string& zoneName, std::size_t index) {
    const std::string context =
            "el marcador " + std::to_string(index + 1) + " de la zona '" + zoneName + "'";

    Marker marker{};
    marker.type = markerTypeFromString(requireString(table, "type", context));
    marker.x = static_cast<std::int32_t>(
            requireInteger(table, "x", 0, std::numeric_limits<std::int32_t>::max(), context));
    marker.y = static_cast<std::int32_t>(
            requireInteger(table, "y", 0, std::numeric_limits<std::int32_t>::max(), context));
    marker.destination = readDestination(table, context);

    // "npc" es obligatorio en un marcador NPC y no tiene sentido en los demás.
    if (marker.type == MarkerType::NPC) {
        marker.npc = npcTypeFromString(requireString(table, "npc", context));
    } else if (table.contains("npc")) {
        throw std::runtime_error("'npc' solo se permite en marcadores de tipo NPC, en " + context);
    }
    return marker;
}

// Lee un sprite colocado de la lista [[zona.sprites]]. index sirve solo para decir en cuál está el
// error (empieza a contar desde 1).
PlacedSprite readSprite(const toml::table& table, const std::string& zoneName, std::size_t index) {
    const std::string context =
            "el sprite " + std::to_string(index + 1) + " de la zona '" + zoneName + "'";
    constexpr std::int64_t MAX = std::numeric_limits<std::int32_t>::max();

    PlacedSprite sprite{};
    sprite.sprite = requireString(table, "sprite", context);
    sprite.x = static_cast<std::int32_t>(requireInteger(table, "x", 0, MAX, context));
    sprite.y = static_cast<std::int32_t>(requireInteger(table, "y", 0, MAX, context));
    sprite.width = static_cast<std::int32_t>(requireInteger(table, "width", 1, MAX, context));
    sprite.height = static_cast<std::int32_t>(requireInteger(table, "height", 1, MAX, context));
    return sprite;
}

// Lee una zona completa: nombre, tamaño, las tres capas y los marcadores.
// type no está en el archivo: lo decide quien llama según la tabla (farm, cabin, dungeon...).
// label es cómo se llama la zona en los mensajes de error (por ejemplo "farm" o "dungeon 2").
Zone readZone(const toml::table& table, MapZone type, const std::string& label) {
    const std::string context = "la zona '" + label + "'";
    constexpr std::int64_t MAX_SIZE = std::numeric_limits<std::int32_t>::max();

    Zone zone{};
    zone.type = type;
    zone.name = requireString(table, "name", context);
    zone.width = static_cast<std::int32_t>(requireInteger(table, "width", 1, MAX_SIZE, context));
    zone.height = static_cast<std::int32_t>(requireInteger(table, "height", 1, MAX_SIZE, context));

    // Las tres capas miden lo mismo: width * height celdas.
    const std::size_t cellCount =
            static_cast<std::size_t>(zone.width) * static_cast<std::size_t>(zone.height);
    zone.ground = readLayer(table, "ground", label, cellCount);
    zone.objects = readLayer(table, "objects", label, cellCount);
    zone.collision = readLayer(table, "collision", label, cellCount);

    // Los marcadores son opcionales: una zona sin la lista "markers" queda con cero marcadores.
    // Si la lista existe, tiene que ser una lista de tablas ([[zona.markers]]).
    const toml::node* markersNode = table.get("markers");
    if (markersNode != nullptr) {
        const toml::array* markers = markersNode->as_array();
        if (markers == nullptr) {
            throw std::runtime_error("'markers' debe ser una lista [[...markers]] en " + context);
        }

        std::size_t index = 0;
        for (const toml::node& element: *markers) {
            const toml::table* markerTable = element.as_table();
            if (markerTable == nullptr) {
                throw std::runtime_error("Hay un marcador que no es una tabla en " + context);
            }
            zone.markers.push_back(readMarker(*markerTable, label, index));
            ++index;
        }
    }

    // Los sprites también son opcionales: los mapas viejos no tienen la lista "sprites".
    const toml::node* spritesNode = table.get("sprites");
    if (spritesNode != nullptr) {
        const toml::array* sprites = spritesNode->as_array();
        if (sprites == nullptr) {
            throw std::runtime_error("'sprites' debe ser una lista [[...sprites]] en " + context);
        }

        std::size_t index = 0;
        for (const toml::node& element: *sprites) {
            const toml::table* spriteTable = element.as_table();
            if (spriteTable == nullptr) {
                throw std::runtime_error("Hay un sprite que no es una tabla en " + context);
            }
            zone.sprites.push_back(readSprite(*spriteTable, label, index));
            ++index;
        }
    }
    return zone;
}

// Escritura (save): el camino inverso

toml::array layerToArray(const Layer& layer) {
    toml::array array;
    for (const std::uint16_t cell: layer.cells) {
        // cppcheck-suppress useStlAlgorithm ; toml::array no es un contenedor estándar: un bucle
        // simple se entiende mejor
        array.push_back(static_cast<std::int64_t>(cell));
    }
    return array;
}

toml::table markerToTable(const Marker& marker) {
    toml::table table;
    table.insert_or_assign("type", markerTypeToString(marker.type));
    table.insert_or_assign("x", static_cast<std::int64_t>(marker.x));
    table.insert_or_assign("y", static_cast<std::int64_t>(marker.y));

    if (marker.npc.has_value()) {
        table.insert_or_assign("npc", npcTypeToString(*marker.npc));
    }

    if (marker.destination.has_value()) {
        toml::table destination;
        destination.insert_or_assign("zone", mapZoneToString(marker.destination->zone));
        destination.insert_or_assign("level", static_cast<std::int64_t>(marker.destination->level));
        destination.is_inline(true);  // se escribe como { zone = ..., level = ... }
        table.insert_or_assign("destination", std::move(destination));
    }
    return table;
}

toml::table spriteToTable(const PlacedSprite& sprite) {
    toml::table table;
    table.insert_or_assign("sprite", sprite.sprite);
    table.insert_or_assign("x", static_cast<std::int64_t>(sprite.x));
    table.insert_or_assign("y", static_cast<std::int64_t>(sprite.y));
    table.insert_or_assign("width", static_cast<std::int64_t>(sprite.width));
    table.insert_or_assign("height", static_cast<std::int64_t>(sprite.height));
    return table;
}

toml::table zoneToTable(const Zone& zone) {
    toml::table table;
    table.insert_or_assign("name", zone.name);
    table.insert_or_assign("width", static_cast<std::int64_t>(zone.width));
    table.insert_or_assign("height", static_cast<std::int64_t>(zone.height));
    table.insert_or_assign("ground", layerToArray(zone.ground));
    table.insert_or_assign("objects", layerToArray(zone.objects));
    table.insert_or_assign("collision", layerToArray(zone.collision));

    toml::array markers;
    for (const Marker& marker: zone.markers) {
        // cppcheck-suppress useStlAlgorithm ; igual que arriba
        markers.push_back(markerToTable(marker));
    }
    table.insert_or_assign("markers", std::move(markers));

    toml::array sprites;
    for (const PlacedSprite& sprite: zone.sprites) {
        // cppcheck-suppress useStlAlgorithm ; igual que arriba: un bucle simple se entiende mejor
        sprites.push_back(spriteToTable(sprite));
    }
    table.insert_or_assign("sprites", std::move(sprites));
    return table;
}

}  // namespace

WorldMap MapSerializer::load(const std::filesystem::path& path) {
    try {
        const toml::table root = toml::parse_file(path.string());

        // Los mundos de otra versión (o sin versión) se rechazan: no hay migración.
        const toml::value<std::int64_t>* format = root["format"].as_integer();
        if (format == nullptr || format->get() != MapSerializer::FORMAT_VERSION) {
            throw std::runtime_error("Formato de mundo no soportado: se esperaba format = " +
                                     std::to_string(MapSerializer::FORMAT_VERSION));
        }

        WorldMap map;
        map.name = requireString(root, "name", "el mapa");

        // Una tabla por zona del catálogo, con el nombre de la tabla que dice el catálogo.
        for (const ZoneInfo& info: zoneCatalog()) {
            map.zones.push_back(
                    readZone(requireTable(root, info.tomlKey), info.type, info.tomlKey));
        }

        // El mapa mundi: una posición por cada zona exterior, en la lista [[layout]].
        const toml::array* placements = root["layout"].as_array();
        if (placements == nullptr) {
            throw std::runtime_error("Falta la lista [[layout]]");
        }
        std::size_t placementIndex = 0;
        for (const toml::node& node: *placements) {
            const toml::table* placementTable = node.as_table();
            const std::string context =
                    "la posición " + std::to_string(placementIndex + 1) + " del mapa mundi";
            if (placementTable == nullptr) {
                throw std::runtime_error("Hay una posición del mapa mundi que no es una tabla");
            }
            constexpr std::int64_t MAX_COORDINATE = std::numeric_limits<std::int32_t>::max();
            Placement placement{};
            placement.zone = mapZoneFromString(requireString(*placementTable, "zone", context));
            placement.x = static_cast<std::int32_t>(
                    requireInteger(*placementTable, "x", 0, MAX_COORDINATE, context));
            placement.y = static_cast<std::int32_t>(
                    requireInteger(*placementTable, "y", 0, MAX_COORDINATE, context));
            map.layout.push_back(placement);
            ++placementIndex;
        }

        // La mazmorra es una lista [[dungeon]]: un bloque por nivel, en orden.
        const toml::array* levels = root["dungeon"].as_array();
        if (levels == nullptr) {
            throw std::runtime_error("Falta la lista [[dungeon]]");
        }

        std::size_t index = 0;
        for (const toml::node& level: *levels) {
            const toml::table* levelTable = level.as_table();
            if (levelTable == nullptr) {
                throw std::runtime_error("Hay un nivel de la mazmorra que no es una tabla");
            }
            map.dungeon.push_back(readZone(*levelTable, MapZone::DUNGEON,
                                           "dungeon " + std::to_string(index + 1)));
            ++index;
        }
        return map;
    } catch (const toml::parse_error& error) {
        throw std::runtime_error("No se pudo leer el archivo TOML '" + path.string() +
                                 "': " + std::string(error.what()));
    }
}

void MapSerializer::save(const WorldMap& map, const std::filesystem::path& path) {
    toml::table root;
    root.insert_or_assign("format", static_cast<std::int64_t>(MapSerializer::FORMAT_VERSION));
    root.insert_or_assign("name", map.name);
    for (const Zone& zone: map.zones) {
        const ZoneInfo* info = findZoneInfo(zone.type);
        if (info == nullptr) {
            throw std::runtime_error("La zona '" + zone.name + "' no es de un tipo que se guarde");
        }
        root.insert_or_assign(info->tomlKey, zoneToTable(zone));
    }

    toml::array layout;
    for (const Placement& placement: map.layout) {
        toml::table table;
        table.insert_or_assign("zone", mapZoneToString(placement.zone));
        table.insert_or_assign("x", static_cast<std::int64_t>(placement.x));
        table.insert_or_assign("y", static_cast<std::int64_t>(placement.y));
        // cppcheck-suppress useStlAlgorithm ; igual que arriba
        layout.push_back(std::move(table));
    }
    root.insert_or_assign("layout", std::move(layout));

    toml::array dungeon;
    for (const Zone& level: map.dungeon) {
        // cppcheck-suppress useStlAlgorithm ; igual que arriba
        dungeon.push_back(zoneToTable(level));
    }
    root.insert_or_assign("dungeon", std::move(dungeon));

    std::ofstream file(path);
    if (!file) {
        throw std::runtime_error("No se pudo abrir '" + path.string() + "' para escribir");
    }
    file << root;
    if (!file) {
        throw std::runtime_error("Error al escribir '" + path.string() + "'");
    }
}
