#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "server/model/dungeon/dungeonLevel.h"

class Dungeon {
private:
    uint16_t nextHordeId{1};
    std::vector<DungeonLevel> levels;
    const GameConfig& config;

public:
    explicit Dungeon(const GameConfig& config);
    DungeonLevel& getLevel(uint8_t levelNumber);
    const DungeonLevel& getLevel(uint8_t levelNumber) const;

    void resetSpawns();

    void updateTick(float deltaTime);
};
