#include "editor/controller/Tools.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

#include "common/map/ZoneCatalog.h"
#include "editor/controller/Commands.h"

namespace {
struct Cell {
    int32_t x;
    int32_t y;
};

bool isInside(const Zone& zone, int32_t x, int32_t y) {
    return x >= 0 && y >= 0 && x < zone.width && y < zone.height;
}

std::optional<std::size_t> findMarkerAt(const Zone& zone, int32_t x, int32_t y) {
    for (std::size_t i = 0; i < zone.markers.size(); ++i) {
        if (zone.markers[i].x == x && zone.markers[i].y == y) {
            return i;
        }
    }
    return std::nullopt;
}

SpriteFootprint footprintOf(const PlacedSprite& sprite) {
    return SpriteFootprint{sprite.x, sprite.y, sprite.width, sprite.height};
}

SpriteFootprint blockingFootprintOf(const PlacedSprite& placed) {
    const SpriteFootprint footprint = footprintOf(placed);
    const SpriteDefinition* sprite = findSprite(placed.sprite);
    return sprite == nullptr ? footprint : collisionFootprint(*sprite, footprint);
}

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

void addRemoveMarkerCommands(std::vector<std::unique_ptr<Command>>& commands, const ZoneId& zoneId,
                             const Zone& zone, const std::vector<std::size_t>& markerIndexes) {
    for (const std::size_t markerIndex: markerIndexes) {
        // cppcheck-suppress useStlAlgorithm
        commands.push_back(std::make_unique<RemoveMarkerCommand>(zoneId, markerIndex,
                                                                 zone.markers[markerIndex]));
    }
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
        return nullptr;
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
        return nullptr;
    }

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

std::unique_ptr<Command> RemoveMarkerHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                  int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    if (zone == nullptr) {
        return nullptr;
    }
    const std::optional<std::size_t> index = findMarkerAt(*zone, x, y);
    if (!index.has_value()) {
        return nullptr;
    }
    return std::make_unique<RemoveMarkerCommand>(zoneId, *index, zone->markers[*index]);
}

std::unique_ptr<Command> PlaceSpriteHandler::use(const WorldMap& map, const ZoneId& zoneId,
                                                 int32_t x, int32_t y) const {
    const Zone* zone = map.findZone(zoneId.zone, zoneId.level);
    const SpriteDefinition* sprite = findSprite(spriteId);
    if (zone == nullptr || sprite == nullptr) {
        return nullptr;
    }
    const SpriteFootprint footprint = footprintFromBottomLeft(*sprite, x, y);
    if (placementProblem(*zone, *sprite, footprint.left, footprint.top, std::nullopt).has_value()) {
        return nullptr;
    }

    std::vector<std::unique_ptr<Command>> commands;
    commands.push_back(std::make_unique<AddSpriteCommand>(
            zoneId, PlacedSprite{sprite->id, footprint.left, footprint.top, footprint.width,
                                 footprint.height}));
    commands.push_back(std::make_unique<CellCommand>(
            zoneId, LayerId::COLLISION,
            collisionChanges(*zone, {}, {collisionFootprint(*sprite, footprint)})));

    std::vector<Marker> markers;
    for (const SpriteMarkerCell& cell: spriteMarkerCells(*sprite, footprint)) {
        if (findMarkerAt(*zone, cell.x, cell.y).has_value()) {
            continue;
        }
        Marker marker{};
        marker.type = cell.type;
        marker.x = cell.x;
        marker.y = cell.y;
        if (cell.type == MarkerType::DOOR || cell.type == MarkerType::STAIRS) {
            if (sprite->leadsToBuilding) {
                const ZoneInfo* info = findZoneInfo(zoneId.zone);
                if (info == nullptr || !info->building.has_value()) {
                    return nullptr;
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
        // cppcheck-suppress useStlAlgorithm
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
        return nullptr;
    }
    const PlacedSprite& placed = zone->sprites[*index];

    std::vector<std::unique_ptr<Command>> commands;
    commands.push_back(std::make_unique<RemoveSpriteCommand>(zoneId, *index, placed));
    commands.push_back(std::make_unique<CellCommand>(
            zoneId, LayerId::COLLISION,
            collisionChanges(*zone, {blockingFootprintOf(placed)}, {})));

    const SpriteDefinition* sprite = findSprite(placed.sprite);
    if (sprite != nullptr) {
        addRemoveMarkerCommands(commands, zoneId, *zone,
                                spriteMarkerIndexes(*zone, *sprite, footprintOf(placed)));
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
        return nullptr;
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

    const std::vector<std::size_t> markerIndexes =
            spriteMarkerIndexes(*zone, *sprite, footprintOf(before));
    addRemoveMarkerCommands(commands, zoneId, *zone, markerIndexes);

    for (auto it = markerIndexes.rbegin(); it != markerIndexes.rend(); ++it) {
        Marker moved = zone->markers[*it];
        moved.x += target.left - before.x;
        moved.y += target.top - before.y;
        commands.push_back(std::make_unique<PlaceMarkerCommand>(zoneId, moved));
    }
    return std::make_unique<CompositeCommand>(std::move(commands));
}
