
#pragma once

#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "common/config/game_config.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/enemy_factory.h"
#include "server/model/mining/rockNode.h"

class HordeIdGenerator {
private:
    uint16_t nextId{1};

public:
    uint16_t next() { return nextId++; }
};

class DungeonLevel {
private:
    uint8_t levelNumber;
    std::vector<RockNode> rocks;
    std::vector<std::unique_ptr<Enemy>> enemies;
    const GameConfig& config;
    EnemyFactory enemyFactory;
    std::mt19937 rng;
    uint16_t nextId{1};
    // Contador compartido entre niveles de la misma mazmorra.
    std::shared_ptr<HordeIdGenerator> hordeIds;

    MineralType getMineralType();
    void generateNodes();
    void enemySpawn();
    bool rollChance(float probability);
    int chance();

    void spawnSkulls();
    void spawnOrcs();
    void spawnVampires();
    void spawnSkeletons();
    void updateVampireFrenzy();

public:
    DungeonLevel(uint8_t levelNumber, const GameConfig& config,
                 std::shared_ptr<HordeIdGenerator> hordeIds);

    DungeonLevel(const DungeonLevel&) = delete;
    DungeonLevel& operator=(const DungeonLevel&) = delete;
    DungeonLevel(DungeonLevel&&) = default;
    DungeonLevel& operator=(DungeonLevel&&) = delete;

    void populateSpawns();
    void updateTick(float deltaTime);
    void spawnOrcHorde(const Position& center);
    // Avisa de sangre derramada en una posición: los vampiros muertos cerca reviven.
    void notifyBloodAt(const Position& position, float radius);

    uint8_t getLevelNumber() const { return levelNumber; }
    std::vector<RockNode>& getRocks() { return rocks; }
    const std::vector<RockNode>& getRocks() const { return rocks; }
    std::vector<std::unique_ptr<Enemy>>& getEnemies() { return enemies; }
    const std::vector<std::unique_ptr<Enemy>>& getEnemies() const { return enemies; }
};
