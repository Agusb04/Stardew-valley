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
    // Contador compartido entre niveles de la misma mazmorra para que cada
    // manada tenga un ID distinto.
    uint16_t& nextHordeId;
    MineralType getMineralType();

public:
    DungeonLevel(uint8_t levelNumber, const GameConfig& config, uint16_t& hordeIdCounter);

    void populateSpawns();
    void updateTick(float deltaTime);
    void spawnOrcHorde(const Position& center);

    // Getters
    uint8_t getLevelNumber() const { return levelNumber; }
    std::vector<RockNode>& getRocks() { return rocks; }
    const std::vector<RockNode>& getRocks() const { return rocks; }
    std::vector<std::unique_ptr<Enemy>>& getEnemies() { return enemies; }
    const std::vector<std::unique_ptr<Enemy>>& getEnemies() const { return enemies; }
};
