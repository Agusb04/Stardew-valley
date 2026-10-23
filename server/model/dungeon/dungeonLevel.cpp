#include "server/model/dungeon/dungeonLevel.h"

#include <memory>
#include <random>

#include "server/model/entities/enemy_factory.h"

DungeonLevel::DungeonLevel(uint8_t levelNumber): levelNumber(levelNumber) { populateSpawns(); }

void DungeonLevel::populateSpawns() {
    rocks.clear();
    enemies.clear();

    static std::mt19937 rng(1357 + levelNumber);
    std::uniform_int_distribution<int> chance(1, 100);

    uint16_t nextId = 1;

    // 1. Generación de nodos minerales según probabilidades del enunciado
    // Simulamos 6 a 10 puntos de spawn de piedras por sala
    int rockCount = 6 + (levelNumber % 5);

    for (int i = 0; i < rockCount; ++i) {
        Position position{static_cast<float>(i * 40 + 50),
                          static_cast<float>(levelNumber * 30 + 50)};

        int roll = chance(rng);
        MineralType type;

        if (levelNumber >= 5 && roll <= 10) {
            type = MineralType::GOLD;
        } else if (roll <= 25) {
            type = MineralType::SILVER;
        } else if (roll <= 55) {
            type = MineralType::LAPIS;
        } else {
            type = MineralType::COAL;
        }

        rocks.emplace_back(nextId++, type, position);
    }

    // 2. Spawns de Enemigos
    if (chance(rng) <= 40) {
        EnemyType skullType =
                (chance(rng) <= 50) ? EnemyType::SKULL_BLUE_FLAME : EnemyType::SKULL_GREEN_FLAME;
        enemies.push_back(EnemyFactory::createEnemy(nextId++, skullType, {200.0f, 200.0f}));
    }

    // Orcos: Spawnean en grupos de 3 a 6
    if (levelNumber >= 2 && chance(rng) <= 50) {
        int groupSize = 3 + (chance(rng) % 4);  // 3 a 6 orcos
        for (int k = 0; k < groupSize; ++k) {
            Position position{static_cast<float>(100 + (k * 20)), 150.0f};
            enemies.push_back(EnemyFactory::createEnemy(nextId++, EnemyType::ORC, position));
        }
    }

    // Vampiros: Spawnean en pareja (Vampiro y Vampira)
    if (levelNumber >= 6 && chance(rng) <= 30) {
        uint16_t maleId = nextId++;
        uint16_t femaleId = nextId++;

        enemies.push_back(EnemyFactory::createEnemy(maleId, EnemyType::VAMPIRE_MALE,
                                                    {300.0f, 100.0f}, femaleId));
        enemies.push_back(EnemyFactory::createEnemy(femaleId, EnemyType::VAMPIRE_FEMALE,
                                                    {320.0f, 100.0f}, maleId));
    }

    // Esqueletos: Spawnean solos
    if (chance(rng) <= 60) {
        enemies.push_back(
                EnemyFactory::createEnemy(nextId++, EnemyType::SKELETON, {150.0f, 300.0f}));
    }
}

void DungeonLevel::updateTick(float deltaTime) {
    for (auto& enemy: enemies) {
        enemy->updateTick(deltaTime);
    }
}
