#pragma once

#include <memory>
#include <vector>

#include "server/model/dungeon/dungeonLevel.h"

class Dungeon {
private:
    std::vector<DungeonLevel> levels;
    const GameConfig& config;

public:
    explicit Dungeon(const GameConfig& config);
    DungeonLevel& getLevel(uint8_t levelNumber);

    void resetSpawns();

    void updateTick(float deltaTime);
};
