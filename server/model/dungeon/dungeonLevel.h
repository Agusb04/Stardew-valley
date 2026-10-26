#pragma once

#include <cstdint>
#include <memory>
#include <random>
#include <vector>

#include "common/config/game_config.h"
#include "server/model/entities/enemy.h"
#include "server/model/entities/enemy_factory.h"
#include "server/model/mining/rockNode.h"

class DungeonLevel {
private:
    uint8_t levelNumber;  // Del 1 al 10
    std::vector<RockNode> rocks;
    std::vector<std::unique_ptr<Enemy>> enemies;
    const GameConfig& config;
    EnemyFactory enemyFactory;
    std::mt19937 rng;    // Generador de numeros aleatorios
    uint16_t nextId{1};  // ID para enemigos y rocas
    // Compartido entre niveles para que cada manada tenga un ID distinto.
    inline static uint16_t nextHordeId{1};
    MineralType getMineralType();

public:
    explicit DungeonLevel(uint8_t levelNumber, const GameConfig& config);

    void populateSpawns();
    void updateTick(float deltaTime);

    // Getters
    uint8_t getLevelNumber() const { return levelNumber; }
    std::vector<RockNode>& getRocks() { return rocks; }
    std::vector<std::unique_ptr<Enemy>>& getEnemies() { return enemies; }
};
