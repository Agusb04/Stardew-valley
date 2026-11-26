#include "server/model/dungeon/dungeon.h"

#include <algorithm>
#include <cstdlib>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "common/constants/model/DungeonLimits.h"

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

// Solo se colocan lanzallamas con una pared real al norte o al oeste del piso afectado.
std::vector<std::pair<Position, DungeonTrapType>> wallTrapCellsOf(
        const Zone& zone, const std::vector<Position>& cells) {
    std::vector<std::pair<Position, DungeonTrapType>> result;
    for (const Position& cell: cells) {
        const int x = static_cast<int>(cell.x);
        const int y = static_cast<int>(cell.y);
        if (y > 0 && zone.collision.cells[zone.index(x, y - 1)] != 0) {
            result.emplace_back(cell, DungeonTrapType::FLAME_DOWN);
        } else if (x > 0 && zone.collision.cells[zone.index(x - 1, y)] != 0) {
            result.emplace_back(cell, DungeonTrapType::FLAME_RIGHT);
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
        auto wallCells = wallTrapCellsOf(*zone, cells);
        levels.emplace_back(i, config, hordeIds, std::move(cells), std::move(wallCells));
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
