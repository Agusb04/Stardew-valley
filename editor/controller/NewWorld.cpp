#include "editor/controller/NewWorld.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <string>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/ZoneCatalog.h"

namespace {

constexpr int32_t DUNGEON_LEVEL_SIZE = 31;

// Cuántas zonas exteriores hay por fila en la cuadrícula inicial del mapa mundi.
constexpr int PLACEMENT_COLUMNS = 3;

// Una zona vacía: sin suelo ni objetos, y con el borde bloqueado y el interior libre.
Zone makeEmptyZone(const std::string& name, MapZone type, int32_t width, int32_t height) {
    Zone zone{};
    zone.name = name;
    zone.type = type;
    zone.width = width;
    zone.height = height;

    const auto cells = static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
    zone.ground.cells.assign(cells, 0);
    zone.objects.cells.assign(cells, 0);
    zone.collision.cells.assign(cells, 0);

    for (int32_t x = 0; x < width; ++x) {
        zone.collision.cells[zone.index(x, 0)] = 1;           // borde de arriba
        zone.collision.cells[zone.index(x, height - 1)] = 1;  // borde de abajo
    }
    for (int32_t y = 0; y < height; ++y) {
        zone.collision.cells[zone.index(0, y)] = 1;          // borde de la izquierda
        zone.collision.cells[zone.index(width - 1, y)] = 1;  // borde de la derecha
    }
    return zone;
}

// El nombre del catálogo empieza en minúscula ("zona de Pierre"): para el nombre de la zona se le
// pone la inicial en mayúscula.
std::string capitalized(std::string text) {
    if (!text.empty()) {
        text[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(text[0])));
    }
    return text;
}

}  // namespace

WorldMap createNewWorld(const std::string& name) {
    WorldMap map{};
    map.name = name;

    for (const ZoneInfo& info: zoneCatalog()) {
        map.zones.push_back(makeEmptyZone(capitalized(info.label), info.type, info.defaultWidth,
                                          info.defaultHeight));
    }

    for (uint8_t n = DUNGEON_MIN_LEVEL; n <= DUNGEON_MAX_LEVEL; ++n) {
        map.dungeon.push_back(makeEmptyZone("Mazmorra nivel " + std::to_string(n), MapZone::DUNGEON,
                                            DUNGEON_LEVEL_SIZE, DUNGEON_LEVEL_SIZE));
    }

    // Las zonas exteriores, en filas de PLACEMENT_COLUMNS: las de una fila se tocan por el lado y
    // cada fila empieza debajo de la más alta de la anterior.
    int32_t x = 0;
    int32_t y = 0;
    int32_t rowHeight = 0;
    int column = 0;
    for (const ZoneInfo& info: zoneCatalog()) {
        if (info.kind != ZoneKind::OUTDOOR) {
            continue;
        }
        map.layout.push_back(Placement{info.type, x, y});
        x += info.defaultWidth;
        rowHeight = std::max(rowHeight, info.defaultHeight);
        if (++column == PLACEMENT_COLUMNS) {
            column = 0;
            x = 0;
            y += rowHeight;
            rowHeight = 0;
        }
    }
    return map;
}
