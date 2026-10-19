#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "server/model/entities/enemy.h"
#include "server/model/mining/rockNode.h"

class DungeonLevel {
private:
    uint8_t levelNumber;  // Del 1 al 10
    std::vector<RockNode> rocks;
    std::vector<std::unique_ptr<Enemy>> enemies;

public:
    explicit DungeonLevel(uint8_t levelNumber);

    void populateSpawns();
    void updateTick(float deltaTime);

    // Getters
    uint8_t getLevelNumber() const { return levelNumber; }
    std::vector<RockNode>& getRocks() { return rocks; }
    std::vector<std::unique_ptr<Enemy>>& getEnemies() { return enemies; }
};