#pragma once

#include <memory>
#include <vector>

#include "server/model/dungeon/dungeon_level.h"

class Dungeon {
private:
    std::vector<DungeonLevel> levels;

public:
    Dungeon();

    DungeonLevel& get_level(uint8_t level_number);

    void reset_spawns();

    void update_tick(float delta_time);
};