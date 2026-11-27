#include "common/map/SpritePlacement.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

namespace {

// ¿La celda (x, y) está dentro de la huella?
bool covers(const PlacedSprite& sprite, int32_t x, int32_t y) {
    return x >= sprite.x && x < sprite.x + sprite.width && y >= sprite.y &&
           y < sprite.y + sprite.height;
}

bool isInside(const Zone& zone, int32_t x, int32_t y) {
    return x >= 0 && y >= 0 && x < zone.width && y < zone.height;
}

}  // namespace

SpriteFootprint footprintFromBottomLeft(const SpriteDefinition& sprite, int32_t cellX,
                                        int32_t cellY) {
    return SpriteFootprint{cellX, cellY - sprite.heightCells + 1, sprite.widthCells,
                           sprite.heightCells};
}

std::pair<int32_t, int32_t> flameTargetCell(const SpriteDefinition& sprite, int32_t left,
                                            int32_t top) {
    switch (sprite.flameDirection.value_or(Direction::DOWN)) {
        case Direction::UP:
            return {left, top - 1};
        case Direction::DOWN:
            return {left, top + 1};
        case Direction::LEFT:
            return {left - 1, top};
        case Direction::RIGHT:
            return {left + 1, top};
    }
    return {left, top + 1};
}

SpriteFootprint collisionFootprint(const SpriteDefinition& sprite,
                                   const SpriteFootprint& footprint) {
    if (sprite.isSpikes) {
        // Los pinchos se pisan: no bloquean.
        return SpriteFootprint{footprint.left, footprint.top, 0, 0};
    }
    if (sprite.flameDirection.has_value()) {
        // Un lanzallamas va sobre una pared que ya bloquea: no pinta (ni borra) colisión.
        return SpriteFootprint{footprint.left, footprint.top, 0, 0};
    }
    if (sprite.blockedRows <= 0 || sprite.blockedRows >= footprint.height) {
        return footprint;
    }
    return SpriteFootprint{footprint.left, footprint.top + footprint.height - sprite.blockedRows,
                           footprint.width, sprite.blockedRows};
}

std::vector<SpriteMarkerCell> spriteMarkerCells(const SpriteDefinition& sprite,
                                                const SpriteFootprint& footprint) {
    std::vector<SpriteMarkerCell> cells;
    const int32_t bottom = footprint.top + footprint.height - 1;

    // La puerta (o la escalera): en la celda de la puerta del dibujo.
    if (sprite.hasDoor()) {
        if (sprite.leadsToBuilding) {
            cells.push_back({MarkerType::DOOR, footprint.left + sprite.doorCellX,
                             footprint.top + sprite.doorCellY});
        } else if (sprite.createsMarker.has_value()) {
            cells.push_back({*sprite.createsMarker, footprint.left + sprite.doorCellX,
                             footprint.top + sprite.doorCellY});
        }
    }
    // La cabaña: marca dónde está, en la esquina de arriba a la izquierda.
    if (sprite.isCabin) {
        cells.push_back({MarkerType::CABIN, footprint.left, footprint.top});
    }
    // Una cama o un comerciante: en la celda de abajo a la izquierda.
    if (sprite.createsMarker == MarkerType::BED || sprite.createsMarker == MarkerType::NPC) {
        cells.push_back({*sprite.createsMarker, footprint.left, bottom});
    }
    return cells;
}

bool markerHasSprite(const Zone& zone, const Marker& marker) {
    for (const PlacedSprite& placed: zone.sprites) {
        const SpriteDefinition* sprite = findSprite(placed.sprite);
        if (sprite == nullptr) {
            continue;
        }
        const SpriteFootprint footprint{placed.x, placed.y, placed.width, placed.height};
        const std::vector<SpriteMarkerCell> cells = spriteMarkerCells(*sprite, footprint);
        const bool creates =
                std::any_of(cells.begin(), cells.end(), [&marker](const SpriteMarkerCell& cell) {
                    return cell.type == marker.type && cell.x == marker.x && cell.y == marker.y;
                });
        if (creates) {
            return true;
        }
    }
    return false;
}

bool spritesOverlap(const PlacedSprite& a, const PlacedSprite& b) {
    // Dos rectángulos se superponen si, en cada eje, ninguno queda del todo a un lado del otro.
    return a.x < b.x + b.width && b.x < a.x + a.width && a.y < b.y + b.height &&
           b.y < a.y + a.height;
}

std::optional<std::size_t> spriteIndexAt(const Zone& zone, int32_t x, int32_t y) {
    for (std::size_t i = zone.sprites.size(); i > 0; --i) {
        if (covers(zone.sprites[i - 1], x, y)) {
            return i - 1;
        }
    }
    return std::nullopt;
}

std::optional<std::string> placementProblem(const Zone& zone, const SpriteDefinition& sprite,
                                            int32_t left, int32_t top,
                                            std::optional<std::size_t> ignore) {
    const int32_t width = sprite.widthCells;
    const int32_t height = sprite.heightCells;

    // 1. Se sale de la zona.
    if (left < 0 || top < 0 || left + width > zone.width || top + height > zone.height) {
        return "Se sale de la zona";
    }

    // 2. Se superpone con otro objeto (menos con el que se está moviendo, si es el caso).
    const PlacedSprite candidate{sprite.id, left, top, width, height};
    for (std::size_t i = 0; i < zone.sprites.size(); ++i) {
        if (ignore != i && spritesOverlap(candidate, zone.sprites[i])) {
            return "Se superpone con otro objeto";
        }
    }

    // 3a. Un lanzallamas hace lo contrario: tiene que ir sobre una pared, con piso adelante.
    if (sprite.flameDirection.has_value()) {
        if (zone.collision.cells.at(zone.index(left, top)) == 0) {
            return "Un lanzallamas solo se puede poner sobre una pared (una celda bloqueada)";
        }
        const auto [targetX, targetY] = flameTargetCell(sprite, left, top);
        if (!isInside(zone, targetX, targetY) ||
            zone.collision.cells.at(zone.index(targetX, targetY)) != 0) {
            return "Adelante del lanzallamas tiene que haber piso libre";
        }
        return std::nullopt;
    }

    // 3. Pisa una celda bloqueada. Las celdas del objeto que se está moviendo no cuentan: ese
    //    objeto las bloquea él mismo.
    for (int32_t y = top; y < top + height; ++y) {
        for (int32_t x = left; x < left + width; ++x) {
            const bool blocked = zone.collision.cells.at(zone.index(x, y)) != 0;
            const bool blockedByItself = ignore.has_value() && covers(zone.sprites[*ignore], x, y);
            if (blocked && !blockedByItself) {
                return "Pisa una celda bloqueada";
            }
        }
    }

    // 4. Un edificio con puerta necesita lugar enfrente de ella.
    if (sprite.hasDoor()) {
        const int32_t frontX = left + sprite.doorCellX;
        const int32_t frontY = top + sprite.doorCellY + 1;
        if (!isInside(zone, frontX, frontY)) {
            return "No queda lugar para la puerta: la celda de enfrente se sale de la zona";
        }
        if (zone.collision.cells.at(zone.index(frontX, frontY)) != 0) {
            return "No queda lugar para la puerta: la celda de enfrente está bloqueada";
        }
        const auto coveringIndex = spriteIndexAt(zone, frontX, frontY);
        if (coveringIndex.has_value() && ignore != coveringIndex) {
            return "No queda lugar para la puerta: otro objeto tapa la celda de enfrente";
        }
    }
    return std::nullopt;
}
