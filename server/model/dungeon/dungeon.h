#pragma once

#include <memory>
#include <vector>

#include "server/model/dungeon/dungeonLevel.h"

class Dungeon {
private:
    std::vector<DungeonLevel> levels;

public:
    Dungeon();

    DungeonLevel& getLevel(uint8_t levelNumber);

    void resetSpawns();

    void updateTick(float deltaTime);
};