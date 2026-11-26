#include "editor/controller/SpriteTools.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "common/map/ZoneCatalog.h"
#include "editor/controller/CellCommand.h"
#include "editor/controller/CompositeCommand.h"
#include "editor/controller/MarkerCommands.h"
#include "editor/controller/SpriteCommands.h"

namespace {

// ¿Ya hay algún marcador en esa celda?
bool hasMarkerAt(const Zone& zone, int32_t x, int32_t y) {
    return std::any_of(zone.markers.begin(), zone.markers.end(),
                       [x, y](const Marker& m) { return m.x == x && m.y == y; });
}

// Las posiciones (en la lista de marcadores de la zona) de los marcadores que crea este sprite en
// esta huella, de mayor a menor. De mayor a menor porque al sacarlos de a uno, los de atrás no
// cambian de posición.
std::vector<std::size_t> spriteMarkerIndexes(const Zone& zone, const SpriteDefinition& sprite,
                                             const SpriteFootprint& footprint) {
    const std::vector<SpriteMarkerCell> cells = spriteMarkerCells(sprite, footprint);
    std::vector<std::size_t> found;
    for (std::size_t i = zone.markers.size(); i > 0; --i) {
        const Marker& marker = zone.markers[i - 1];
        const bool belongsToSprite =
                std::any_of(cells.begin(), cells.end(), [&marker](const SpriteMarkerCell& cell) {
                    return cell.type == marker.type && cell.x == marker.x && cell.y == marker.y;
                });
        if (belongsToSprite) {
            found.push_back(i - 1);
        }
    }
    return found;
}

// Los cambios en la capa de colisión al sacar los objetos de `toFree` y poner los de `toBlock`:
// solo las celdas que de verdad cambian de valor. Se calcula sobre una copia, así que da bien
// aunque los lugares de antes y de después compartan celdas.
std::vector<CellChange> collisionChanges(const Zone& zone,
                                         const std::vector<SpriteFootprint>& toFree,
                                         const std::vector<SpriteFootprint>& toBlock) {
    std::vector<uint16_t> result = zone.collision.cells;
    auto paint = [&zone, &result](const SpriteFootprint& footprint, uint16_t value) {
        for (int32_t y = footprint.top; y < footprint.top + footprint.height; ++y) {
            for (int32_t x = footprint.left; x < footprint.left + footprint.width; ++x) {
                result.at(zone.index(x, y)) = value;
            }
        }
    };
    for (const SpriteFootprint& footprint: toFree) {
        paint(footprint, 0);
    }
    for (const SpriteFootprint& footprint: toBlock) {
        paint(footprint, 1);
    }

    std::vector<CellChange> changes;
    for (std::size_t i = 0; i < result.size(); ++i) {
        if (result[i] != zone.collision.cells[i]) {
            changes.push_back(CellChange{i, zone.collision.cells[i], result[i]});
        }
    }
    return changes;
}

SpriteFootprint footprintOf(const PlacedSprite& sprite) {
    return SpriteFootprint{sprite.x, sprite.y, sprite.width, sprite.height};
}

// La parte de un sprite colocado que bloquea el paso (un árbol solo bloquea el tronco).
SpriteFootprint blockingFootprintOf(const PlacedSprite& placed) {
    const SpriteFootprint footprint = footprintOf(placed);
    const SpriteDefinition* sprite = findSprite(placed.sprite);
    return sprite == nullptr ? footprint : collisionFootprint(*sprite, footprint);
}

}  // namespace

std::unique_ptr<Command> PlaceSpriteHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                 int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    const SpriteDefinition* sprite = findSprite(spriteId);
    if (zone == nullptr || sprite == nullptr) {
        return nullptr;
    }
    const SpriteFootprint footprint = footprintFromBottomLeft(*sprite, x, y);
    if (placementProblem(*zone, *sprite, footprint.left, footprint.top, std::nullopt).has_value()) {
        return nullptr;  // la posición no es válida: no se coloca nada
    }

    std::vector<std::unique_ptr<Command>> commands;
    commands.push_back(std::make_unique<AddSpriteCommand>(
            zoneId, PlacedSprite{sprite->id, footprint.left, footprint.top, footprint.width,
                                 footprint.height}));
    commands.push_back(std::make_unique<CellCommand>(
            zoneId, LayerId::COLLISION,
            collisionChanges(*zone, {}, {collisionFootprint(*sprite, footprint)})));

    // Los marcadores que crea el sprite (salvo que ya haya otro marcador en esa celda).
    std::vector<Marker> markers;
    for (const SpriteMarkerCell& cell: spriteMarkerCells(*sprite, footprint)) {
        if (hasMarkerAt(*zone, cell.x, cell.y)) {
            continue;
        }
        Marker marker{};
        marker.type = cell.type;
        marker.x = cell.x;
        marker.y = cell.y;
        if (cell.type == MarkerType::DOOR || cell.type == MarkerType::STAIRS) {
            // La puerta de un edificio entra al interior del edificio de esta zona (según el
            // catálogo de zonas); una puerta o escalera suelta no sabe a dónde lleva: hay que
            // decírselo. Sin destino no se coloca nada (ni siquiera el sprite).
            if (sprite->leadsToBuilding) {
                const ZoneInfo* info = findZoneInfo(zoneId.zone);
                if (info == nullptr || !info->building.has_value()) {
                    return nullptr;  // esta zona no tiene un edificio al que entrar
                }
                marker.destination = Destination{*info->building, 0};
            } else if (destination.has_value()) {
                marker.destination = destination;
            } else {
                return nullptr;
            }
        }
        if (cell.type == MarkerType::NPC) {
            marker.npc = sprite->npcType;
        }
        markers.push_back(marker);
    }
    for (const Marker& marker: markers) {
        // cppcheck-suppress useStlAlgorithm ; un bucle simple se entiende mejor que std::transform
        commands.push_back(std::make_unique<PlaceMarkerCommand>(zoneId, marker));
    }
    return std::make_unique<CompositeCommand>(std::move(commands));
}

std::unique_ptr<Command> RemoveSpriteHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                  int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr) {
        return nullptr;
    }
    const std::optional<std::size_t> index = spriteIndexAt(*zone, x, y);
    if (!index.has_value()) {
        return nullptr;  // no hay ningún objeto en esa celda
    }
    const PlacedSprite& placed = zone->sprites[*index];

    std::vector<std::unique_ptr<Command>> commands;
    commands.push_back(std::make_unique<RemoveSpriteCommand>(zoneId, *index, placed));
    commands.push_back(std::make_unique<CellCommand>(
            zoneId, LayerId::COLLISION,
            collisionChanges(*zone, {blockingFootprintOf(placed)}, {})));

    // Si el sprite creó marcadores (un edificio, una puerta, una cama...), también se sacan.
    const SpriteDefinition* sprite = findSprite(placed.sprite);
    if (sprite != nullptr) {
        for (const std::size_t markerIndex:
             spriteMarkerIndexes(*zone, *sprite, footprintOf(placed))) {
            // cppcheck-suppress useStlAlgorithm ; un bucle simple se entiende mejor que
            // std::transform
            commands.push_back(std::make_unique<RemoveMarkerCommand>(zoneId, markerIndex,
                                                                     zone->markers[markerIndex]));
        }
    }
    return std::make_unique<CompositeCommand>(std::move(commands));
}

std::unique_ptr<Command> MoveSpriteHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr || spriteIndex >= zone->sprites.size()) {
        return nullptr;
    }
    const PlacedSprite& before = zone->sprites[spriteIndex];
    const SpriteDefinition* sprite = findSprite(before.sprite);
    if (sprite == nullptr) {
        return nullptr;
    }

    const SpriteFootprint target = footprintFromBottomLeft(*sprite, x, y);
    if (target.left == before.x && target.top == before.y) {
        return nullptr;  // ya está ahí
    }
    if (placementProblem(*zone, *sprite, target.left, target.top, spriteIndex).has_value()) {
        return nullptr;
    }

    const PlacedSprite after{before.sprite, target.left, target.top, before.width, before.height};
    std::vector<std::unique_ptr<Command>> commands;
    commands.push_back(std::make_unique<ReplaceSpriteCommand>(zoneId, spriteIndex, before, after));
    commands.push_back(std::make_unique<CellCommand>(
            zoneId, LayerId::COLLISION,
            collisionChanges(*zone, {blockingFootprintOf(before)}, {blockingFootprintOf(after)})));

    // Si el sprite creó marcadores, se mueven con él: se sacan de donde estaban y se vuelven a
    // poner en el lugar nuevo (con el mismo destino, comerciante, etc.).
    const std::vector<std::size_t> markerIndexes =
            spriteMarkerIndexes(*zone, *sprite, footprintOf(before));
    for (const std::size_t markerIndex: markerIndexes) {  // de mayor a menor posición
        // cppcheck-suppress useStlAlgorithm ; igual que arriba
        commands.push_back(std::make_unique<RemoveMarkerCommand>(zoneId, markerIndex,
                                                                 zone->markers[markerIndex]));
    }
    // Se vuelven a poner de menor a mayor, para que queden en el mismo orden que tenían.
    for (auto it = markerIndexes.rbegin(); it != markerIndexes.rend(); ++it) {
        Marker moved = zone->markers[*it];
        moved.x += target.left - before.x;
        moved.y += target.top - before.y;
        commands.push_back(std::make_unique<PlaceMarkerCommand>(zoneId, moved));
    }
    return std::make_unique<CompositeCommand>(std::move(commands));
}
