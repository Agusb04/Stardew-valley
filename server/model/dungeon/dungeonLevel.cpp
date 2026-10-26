#include "server/model/dungeon/dungeonLevel.h"

#include <algorithm>
#include <memory>
#include <random>
#include <stdexcept>

#include "server/model/entities/enemy_factory.h"

DungeonLevel::DungeonLevel(uint8_t levelNumber, const GameConfig& config):
        levelNumber(levelNumber),
        config(config),
        enemyFactory(config),
        rng(std::random_device{}()) {
    populateSpawns();
}

void DungeonLevel::populateSpawns() {

    rocks.clear();
    enemies.clear();

    std::uniform_int_distribution<int> chance(1, 100);

    const auto rollChance = [&](float probability) {
        if (probability <= 0.0F)
            return false;
        if (probability >= 1.0F)
            return true;

        std::uniform_real_distribution<float> distribution(0.0F, 1.0F);
        return distribution(rng) < probability;
    };

    // 1. Generación de nodos minerales según probabilidades del enunciado
    // Simulamos 6 a 10 puntos de spawn de piedras por sala
    int rockCount = 6 + (levelNumber % 5);

    for (int i = 0; i < rockCount; ++i) {
        Position position{static_cast<float>(i * 40 + 50),
                          static_cast<float>(levelNumber * 30 + 50)};

        MineralType type = getMineralType();

        rocks.emplace_back(nextId++, type, position, config.materials.at(type));
    }

    // 2. Spawns de Enemigos
    const EnemyStatsConfig& skullBlue = config.enemies.at(EnemyType::SKULL_BLUE_FLAME);
    const EnemyStatsConfig& skullGreen = config.enemies.at(EnemyType::SKULL_GREEN_FLAME);
    const uint8_t skullMinLevel =
            std::max(skullBlue.minimum_dungeon_level, skullGreen.minimum_dungeon_level);
    // La calavera aparece una sola vez; la variante se elige 50/50.
    const float skullProbability = skullBlue.spawn_probability + skullGreen.spawn_probability;
    if (levelNumber >= skullMinLevel && rollChance(skullProbability)) {
        EnemyType skullType =
                (chance(rng) <= 50) ? EnemyType::SKULL_BLUE_FLAME : EnemyType::SKULL_GREEN_FLAME;
        enemies.push_back(enemyFactory.createEnemy(nextId++, skullType, {200.0f, 200.0f}));
    }

    // Orcos: Spawnean en grupos de 3 a 6
    const EnemyStatsConfig& orcStats = config.enemies.at(EnemyType::ORC);
    if (levelNumber >= orcStats.minimum_dungeon_level && rollChance(orcStats.spawn_probability)) {
        const uint16_t hordeId = nextHordeId++;
        int groupSize = 3 + (chance(rng) % 4);  // 3 a 6 orcos
        for (int k = 0; k < groupSize; ++k) {
            Position position{static_cast<float>(100 + (k * 20)), 150.0f};
            enemies.push_back(
                    enemyFactory.createEnemy(nextId++, EnemyType::ORC, position, 0, hordeId));
        }
    }

    // Vampiros: Spawnean en pareja (Vampiro y Vampira)
    const EnemyStatsConfig& vampireMale = config.enemies.at(EnemyType::VAMPIRE_MALE);
    const EnemyStatsConfig& vampireFemale = config.enemies.at(EnemyType::VAMPIRE_FEMALE);
    const uint8_t vampireMinLevel =
            std::max(vampireMale.minimum_dungeon_level, vampireFemale.minimum_dungeon_level);
    if (levelNumber >= vampireMinLevel && rollChance(vampireMale.spawn_probability)) {
        uint16_t maleId = nextId++;
        uint16_t femaleId = nextId++;

        enemies.push_back(enemyFactory.createEnemy(maleId, EnemyType::VAMPIRE_MALE,
                                                   {300.0f, 100.0f}, femaleId));
        enemies.push_back(enemyFactory.createEnemy(femaleId, EnemyType::VAMPIRE_FEMALE,
                                                   {320.0f, 100.0f}, maleId));
    }

    // Esqueletos: Spawnean solos
    const EnemyStatsConfig& skeletonStats = config.enemies.at(EnemyType::SKELETON);
    if (levelNumber >= skeletonStats.minimum_dungeon_level &&
        rollChance(skeletonStats.spawn_probability)) {
        enemies.push_back(
                enemyFactory.createEnemy(nextId++, EnemyType::SKELETON, {150.0f, 300.0f}));
    }
}

void DungeonLevel::updateTick(float deltaTime) {
    for (auto& enemy: enemies) {
        enemy->updateTick(deltaTime);
    }
}

MineralType DungeonLevel::getMineralType() {
    uint32_t total = 0;
    for (const auto& [mineral, material]: config.materials) {
        if (material.minimum_dungeon_level <= levelNumber) {
            total += material.spawn_weight;
        }
    }
    if (total == 0) {
        throw std::runtime_error("No hay minerales disponibles para este nivel");
    }

    std::uniform_int_distribution<int> distribution(1, total);
    uint32_t roll = distribution(rng);

    uint32_t acumulado = 0;
    for (const auto& [mineral, material]: config.materials) {
        if (material.minimum_dungeon_level <= levelNumber) {
            acumulado += material.spawn_weight;
            if (roll <= acumulado) {
                return mineral;
            }
        }
    }
    throw std::runtime_error("No se encontró un mineral válido para este nivel");
}
