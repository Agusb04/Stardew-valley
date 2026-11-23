#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "common/map/MapData.h"
#include "server/model/dungeon/dungeonLevel.h"

class Dungeon {
private:
    std::shared_ptr<HordeIdGenerator> hordeIds;
    std::vector<DungeonLevel> levels;
    const GameConfig& config;

public:
    // Cada nivel toma de `world` las celdas caminables donde pueden aparecer rocas y enemigos.
    Dungeon(const GameConfig& config, const WorldMap& world);

    Dungeon(const Dungeon&) = delete;
    Dungeon& operator=(const Dungeon&) = delete;
    Dungeon(Dungeon&&) = delete;
    Dungeon& operator=(Dungeon&&) = delete;

    DungeonLevel& getLevel(uint8_t levelNumber);
    const DungeonLevel& getLevel(uint8_t levelNumber) const;

    void resetSpawns();

    void updateTick(float deltaTime);
};
