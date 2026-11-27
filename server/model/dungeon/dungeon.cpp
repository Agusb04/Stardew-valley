#include "server/model/dungeon/dungeon.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"
#include "common/map/SpriteCatalog.h"
#include "common/map/SpritePlacement.h"

namespace {

// Las rocas y los enemigos no aparecen pegados a las escaleras: quien llega al nivel no deberia
// tener un enemigo encima.
constexpr int32_t SAFE_DISTANCE_FROM_STAIRS = 4;

// Centros de las celdas caminables del nivel, salvo las cercanas a una escalera.
std::vector<Position> spawnCellsOf(const Zone& zone) {
    std::vector<Position> cells;
    for (int32_t y = 0; y < zone.height; ++y) {
        for (int32_t x = 0; x < zone.width; ++x) {
            if (zone.collision.cells[zone.index(x, y)] != 0) {
                continue;
            }
            const bool nearStairs = std::any_of(
                    zone.markers.begin(), zone.markers.end(), [x, y](const Marker& marker) {
                        return std::abs(marker.x - x) <= SAFE_DISTANCE_FROM_STAIRS &&
                               std::abs(marker.y - y) <= SAFE_DISTANCE_FROM_STAIRS;
                    });
            if (!nearStairs) {
                cells.push_back({static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f});
            }
        }
    }
    return cells;
}

DungeonTrapType flameTypeOf(Direction direction) {
    switch (direction) {
        case Direction::UP:
            return DungeonTrapType::FLAME_UP;
        case Direction::DOWN:
            return DungeonTrapType::FLAME_DOWN;
        case Direction::LEFT:
            return DungeonTrapType::FLAME_LEFT;
        case Direction::RIGHT:
            return DungeonTrapType::FLAME_RIGHT;
    }
    return DungeonTrapType::FLAME_DOWN;
}

// Los lanzallamas son los que se colocaron en el editor: cada uno está sobre una pared y tira
// fuego sobre el piso de al lado (la posición que se guarda es la del piso, no la de la pared).
std::vector<std::pair<Position, DungeonTrapType>> wallTrapCellsOf(const Zone& zone) {
    std::vector<std::pair<Position, DungeonTrapType>> result;
    for (const PlacedSprite& placed: zone.sprites) {
        const SpriteDefinition* sprite = findSprite(placed.sprite);
        if (sprite == nullptr || !sprite->flameDirection.has_value()) {
            continue;
        }
        const auto [targetX, targetY] = flameTargetCell(*sprite, placed.x, placed.y);
        if (targetX < 0 || targetY < 0 || targetX >= zone.width || targetY >= zone.height) {
            continue;
        }
        result.emplace_back(
                Position{static_cast<float>(targetX) + 0.5f, static_cast<float>(targetY) + 0.5f},
                flameTypeOf(*sprite->flameDirection));
    }
    return result;
}

// Los pinchos del suelo que se colocaron en el editor (el centro de su celda).
std::vector<Position> spikeCellsOf(const Zone& zone) {
    std::vector<Position> result;
    for (const PlacedSprite& placed: zone.sprites) {
        const SpriteDefinition* sprite = findSprite(placed.sprite);
        if (sprite != nullptr && sprite->isSpikes) {
            result.push_back(
                    {static_cast<float>(placed.x) + 0.5f, static_cast<float>(placed.y) + 0.5f});
        }
    }
    return result;
}

}  // namespace

Dungeon::Dungeon(const GameConfig& config, const WorldMap& world):
        hordeIds(std::make_shared<HordeIdGenerator>()), config(config) {
    levels.reserve(DUNGEON_MAX_LEVEL);
    for (uint8_t i = DUNGEON_MIN_LEVEL; i <= DUNGEON_MAX_LEVEL; ++i) {
        const Zone* zone = world.findZone(MapZone::DUNGEON, i);
        if (zone == nullptr) {
            throw std::runtime_error("El mundo no tiene el nivel " + std::to_string(i) +
                                     " de la mazmorra");
        }
        auto cells = spawnCellsOf(*zone);
        auto wallCells = wallTrapCellsOf(*zone);
        levels.emplace_back(i, config, hordeIds, std::move(cells), std::move(wallCells),
                            spikeCellsOf(*zone));
    }
}

DungeonLevel& Dungeon::getLevel(uint8_t levelNumber) {
    if (levelNumber < DUNGEON_MIN_LEVEL || levelNumber > DUNGEON_MAX_LEVEL) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre " +
                                std::to_string(DUNGEON_MIN_LEVEL) + " y " +
                                std::to_string(DUNGEON_MAX_LEVEL) + ".");
    }
    return levels[levelNumber - DUNGEON_MIN_LEVEL];
}

const DungeonLevel& Dungeon::getLevel(uint8_t levelNumber) const {
    if (levelNumber < DUNGEON_MIN_LEVEL || levelNumber > DUNGEON_MAX_LEVEL) {
        throw std::out_of_range("Nivel de mazmorra inválido. Debe estar entre " +
                                std::to_string(DUNGEON_MIN_LEVEL) + " y " +
                                std::to_string(DUNGEON_MAX_LEVEL) + ".");
    }
    return levels[levelNumber - DUNGEON_MIN_LEVEL];
}

void Dungeon::resetSpawns() {
    for (auto& level: levels) {
        level.populateSpawns();
    }
}

void Dungeon::updateTick(float deltaTime) {
    for (auto& level: levels) {
        level.updateTick(deltaTime);
    }
}
