#include "common/map/WorldLayout.h"

#include <algorithm>
#include <cstddef>
#include <vector>

#include "common/map/SpriteCatalog.h"
#include "common/map/ZoneCatalog.h"

namespace {

// Una zona exterior colocada, con su rectángulo.
struct PlacedZone {
    const Zone* zone;
    WorldRect rect;
};

std::vector<PlacedZone> placedZones(const WorldMap& map) {
    std::vector<PlacedZone> placed;
    for (const ZoneInfo& info: zoneCatalog()) {
        if (info.kind != ZoneKind::OUTDOOR) {
            continue;
        }
        const Zone* zone = map.findZone(info.type, 0);
        const std::optional<WorldRect> rect = placedRect(map, info.type);
        if (zone != nullptr && rect.has_value()) {
            placed.push_back({zone, *rect});
        }
    }
    return placed;
}

// Cuenta las celdas enfrentadas a lo largo de un lado compartido, de `start` a `end` (sin incluir)
// en coordenadas del mapa mundi. Si el lado es vertical se recorren filas y se mira la última
// columna de la zona de la izquierda contra la primera de la de la derecha; si es horizontal se
// recorren columnas y se mira la última fila de la de arriba contra la primera de la de abajo.
void countCells(const PlacedZone& a, const PlacedZone& b, bool vertical, int32_t start, int32_t end,
                Seam& seam) {
    for (int32_t position = start; position < end; ++position) {
        bool walkableA = false;
        bool walkableB = false;
        if (vertical) {
            // a está a la izquierda de b o al revés: la celda de a es la de su columna pegada a b.
            const bool aIsLeft = a.rect.x + a.rect.width == b.rect.x;
            walkableA =
                    isWalkableCell(*a.zone, aIsLeft ? a.rect.width - 1 : 0, position - a.rect.y);
            walkableB =
                    isWalkableCell(*b.zone, aIsLeft ? 0 : b.rect.width - 1, position - b.rect.y);
        } else {
            const bool aIsAbove = a.rect.y + a.rect.height == b.rect.y;
            walkableA =
                    isWalkableCell(*a.zone, position - a.rect.x, aIsAbove ? a.rect.height - 1 : 0);
            walkableB =
                    isWalkableCell(*b.zone, position - b.rect.x, aIsAbove ? 0 : b.rect.height - 1);
        }
        if (walkableA && walkableB) {
            ++seam.openings;
        } else if (walkableA || walkableB) {
            ++seam.mismatches;
        }
    }
}

}  // namespace

namespace {

// ¿La celda está bloqueada solo porque cae en la parte de un sprite por la que se puede pasar (las
// hojas de un árbol)? Los mapas guardados antes de que el tronco fuera lo único que bloquea
// tienen toda la huella bloqueada.
bool isWalkThroughPartOfSprite(const Zone& zone, int32_t x, int32_t y) {
    return std::any_of(zone.sprites.begin(), zone.sprites.end(), [&](const PlacedSprite& placed) {
        const SpriteDefinition* sprite = findSprite(placed.sprite);
        if (sprite == nullptr || sprite->blockedRows <= 0 || sprite->blockedRows >= placed.height) {
            return false;
        }
        const bool inside = x >= placed.x && x < placed.x + placed.width && y >= placed.y &&
                            y < placed.y + placed.height;
        return inside && y < placed.y + placed.height - sprite->blockedRows;
    });
}

}  // namespace

bool isWalkableCell(const Zone& zone, int32_t x, int32_t y) {
    const auto expected =
            static_cast<std::size_t>(zone.width) * static_cast<std::size_t>(zone.height);
    const bool layersOk =
            zone.width > 0 && zone.height > 0 && zone.ground.cells.size() == expected &&
            zone.objects.cells.size() == expected && zone.collision.cells.size() == expected;
    if (!layersOk || x < 0 || y < 0 || x >= zone.width || y >= zone.height) {
        return false;
    }
    return zone.collision.cells[zone.index(x, y)] == 0 || isWalkThroughPartOfSprite(zone, x, y);
}

std::optional<WorldRect> placedRect(const WorldMap& map, MapZone zone) {
    const Placement* placement = map.findPlacement(zone);
    const Zone* data = map.findZone(zone, 0);
    if (placement == nullptr || data == nullptr) {
        return std::nullopt;
    }
    return WorldRect{placement->x, placement->y, data->width, data->height};
}

std::vector<Seam> findSeams(const WorldMap& map) {
    const std::vector<PlacedZone> placed = placedZones(map);
    std::vector<Seam> seams;
    for (std::size_t i = 0; i < placed.size(); ++i) {
        for (std::size_t j = i + 1; j < placed.size(); ++j) {
            const PlacedZone& a = placed[i];
            const PlacedZone& b = placed[j];
            Seam seam{a.zone->type, b.zone->type, 0, 0, 0, 0, 0, 0};

            // Lado vertical: una termina justo donde empieza la otra, y comparten algunas filas.
            const bool sideBySide =
                    a.rect.x + a.rect.width == b.rect.x || b.rect.x + b.rect.width == a.rect.x;
            const int32_t rowStart = std::max(a.rect.y, b.rect.y);
            const int32_t rowEnd = std::min(a.rect.y + a.rect.height, b.rect.y + b.rect.height);
            if (sideBySide && rowStart < rowEnd) {
                const int32_t boundary = a.rect.x + a.rect.width == b.rect.x ? b.rect.x : a.rect.x;
                seam.fromX = boundary;
                seam.toX = boundary;
                seam.fromY = rowStart;
                seam.toY = rowEnd;
                countCells(a, b, true, rowStart, rowEnd, seam);
                seams.push_back(seam);
                continue;
            }

            // Lado horizontal: una termina justo donde empieza la otra, y comparten algunas
            // columnas.
            const bool stacked =
                    a.rect.y + a.rect.height == b.rect.y || b.rect.y + b.rect.height == a.rect.y;
            const int32_t columnStart = std::max(a.rect.x, b.rect.x);
            const int32_t columnEnd = std::min(a.rect.x + a.rect.width, b.rect.x + b.rect.width);
            if (stacked && columnStart < columnEnd) {
                const int32_t boundary = a.rect.y + a.rect.height == b.rect.y ? b.rect.y : a.rect.y;
                seam.fromY = boundary;
                seam.toY = boundary;
                seam.fromX = columnStart;
                seam.toX = columnEnd;
                countCells(a, b, false, columnStart, columnEnd, seam);
                seams.push_back(seam);
            }
        }
    }
    return seams;
}
