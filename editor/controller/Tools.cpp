#include "editor/controller/Tools.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "editor/controller/CellCommand.h"
#include "editor/controller/MarkerCommands.h"

namespace {

// Una celda de la grilla, con sus coordenadas.
struct Cell {
    int32_t x;
    int32_t y;
};

// ¿La celda está dentro de la zona?
bool isInside(const Zone& zone, int32_t x, int32_t y) {
    return x >= 0 && y >= 0 && x < zone.width && y < zone.height;
}

// Busca el marcador que está en la celda. Devuelve su posición en la lista de marcadores de la
// zona, o std::nullopt ("nada") si en esa celda no hay ninguno.
std::optional<std::size_t> findMarkerAt(const Zone& zone, int32_t x, int32_t y) {
    for (std::size_t i = 0; i < zone.markers.size(); ++i) {
        if (zone.markers[i].x == x && zone.markers[i].y == y) {
            return i;
        }
    }
    return std::nullopt;
}

}  // namespace

std::unique_ptr<Command> PaintHandler::use(const WorldMap& map, const ZoneId& zoneId, int32_t x,
                                           int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr || !isInside(*zone, x, y)) {
        return nullptr;
    }

    const std::size_t index = zone->index(x, y);
    const uint16_t before = layerOf(*zone, layer).cells.at(index);
    if (before == value) {
        return nullptr;  // la celda ya tenía ese valor: no hay nada que cambiar
    }

    std::vector<CellChange> changes = {CellChange{index, before, value}};
    return std::make_unique<CellCommand>(zoneId, layer, std::move(changes));
}

std::unique_ptr<Command> FillHandler::use(const WorldMap& map, const ZoneId& zoneId, int32_t x,
                                          int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr || !isInside(*zone, x, y)) {
        return nullptr;
    }

    const std::vector<uint16_t>& cells = layerOf(*zone, layer).cells;
    const uint16_t original = cells.at(zone->index(x, y));
    if (original == value) {
        return nullptr;  // rellenar con el mismo valor no cambia nada
    }

    // Se parte de la celda clickeada. En cada vuelta se saca una celda pendiente, se anota su
    // cambio, y se agregan a la lista de pendientes sus vecinas que valen lo mismo que `original`.
    // `alreadySeen` evita anotar dos veces la misma celda (y entrar en un ciclo infinito).
    std::vector<CellChange> changes;
    std::vector<bool> alreadySeen(cells.size(), false);
    std::vector<Cell> pending = {Cell{x, y}};
    alreadySeen[zone->index(x, y)] = true;

    while (!pending.empty()) {
        const Cell current = pending.back();
        pending.pop_back();
        changes.push_back(CellChange{zone->index(current.x, current.y), original, value});

        const Cell neighbours[4] = {Cell{current.x + 1, current.y}, Cell{current.x - 1, current.y},
                                    Cell{current.x, current.y + 1}, Cell{current.x, current.y - 1}};
        for (const Cell& neighbour: neighbours) {
            if (!isInside(*zone, neighbour.x, neighbour.y)) {
                continue;
            }
            const std::size_t neighbourIndex = zone->index(neighbour.x, neighbour.y);
            if (alreadySeen[neighbourIndex] || cells[neighbourIndex] != original) {
                continue;
            }
            alreadySeen[neighbourIndex] = true;
            pending.push_back(neighbour);
        }
    }
    return std::make_unique<CellCommand>(zoneId, layer, std::move(changes));
}

std::unique_ptr<Command> MarkerHandler::use(const WorldMap& map, const ZoneId& zoneId, int32_t x,
                                            int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr || !isInside(*zone, x, y)) {
        return nullptr;
    }
    if (findMarkerAt(*zone, x, y).has_value()) {
        return nullptr;  // ya hay un marcador en esa celda
    }

    Marker marker = prototype;  // copia del modelo, a la que se le pone la posición
    marker.x = x;
    marker.y = y;
    return std::make_unique<PlaceMarkerCommand>(zoneId, marker);
}

std::unique_ptr<Command> RemoveMarkerHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                  int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr) {
        return nullptr;
    }
    const std::optional<std::size_t> index = findMarkerAt(*zone, x, y);
    if (!index.has_value()) {
        return nullptr;  // no hay nada para sacar
    }
    return std::make_unique<RemoveMarkerCommand>(zoneId, *index, zone->markers[*index]);
}
