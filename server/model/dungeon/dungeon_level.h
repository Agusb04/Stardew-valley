#pragma once

#include <cstdint>
#include <vector>

#include "server/model/entities/enemy.h"
#include "server/model/mining/rock_node.h"

class DungeonLevel {
private:
    uint8_t level_number;  // Del 1 al 10
    std::vector<RockNode> rocks;
    std::vector<Enemy> enemies;

public:
    explicit DungeonLevel(uint8_t level_number);

    void populate_spawns();
    void update_tick(float delta_time);

    // Getters
    uint8_t get_level_number() const { return level_number; }
    std::vector<RockNode>& get_rocks() { return rocks; }
    std::vector<Enemy>& get_enemies() { return enemies; }
};