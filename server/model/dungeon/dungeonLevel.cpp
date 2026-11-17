#include "server/model/dungeon/dungeonLevel.h"

#include <algorithm>
#include <memory>
#include <random>
#include <stdexcept>
#include <utility>

#include "common/constants/model/TileGrid.h"
#include "server/model/entities/enemy_factory.h"

namespace {

bool isVampire(EnemyType type) {
    return type == EnemyType::VAMPIRE_MALE || type == EnemyType::VAMPIRE_FEMALE;
}

}  // namespace

DungeonLevel::DungeonLevel(uint8_t levelNumber, const GameConfig& config,
                           std::shared_ptr<HordeIdGenerator> hordeIds):
        levelNumber(levelNumber),
        config(config),
        enemyFactory(config),
        rng(std::random_device{}()),
        hordeIds(std::move(hordeIds)) {
    populateSpawns();
}

int DungeonLevel::chance() {
    std::uniform_int_distribution<int> distribution(1, 100);
    return distribution(rng);
}

void DungeonLevel::generateNodes() {
    std::uint32_t availableMaterialWeight = 0;
    for (const auto& [mineral, material]: config.materials) {
        if (material.minimum_dungeon_level <= levelNumber) {
            availableMaterialWeight += material.spawn_weight;
        }
    }

    if (availableMaterialWeight > 0) {
        const int rockCount = 6 + (levelNumber % 5);

        for (int i = 0; i < rockCount; ++i) {
            Position position{static_cast<float>(i * 40 + 50),
                              static_cast<float>(levelNumber * 30 + 50)};

            MineralType type = getMineralType();

            rocks.emplace_back(nextId++, type, position, config.materials.at(type));
        }
    }
}

void DungeonLevel::spawnSkulls() {
    const auto skullBlueIt = config.enemies.find(EnemyType::SKULL_BLUE_FLAME);
    const auto skullGreenIt = config.enemies.find(EnemyType::SKULL_GREEN_FLAME);
    if (skullBlueIt != config.enemies.end() && skullGreenIt != config.enemies.end()) {
        const EnemyStatsConfig& skullBlue = skullBlueIt->second;
        const EnemyStatsConfig& skullGreen = skullGreenIt->second;
        const uint8_t skullMinLevel =
                std::max(skullBlue.minimum_dungeon_level, skullGreen.minimum_dungeon_level);
        // La calavera aparece una sola vez; la variante se elige 50/50.
        const float skullProbability = skullBlue.spawn_probability + skullGreen.spawn_probability;
        if (levelNumber >= skullMinLevel && rollChance(skullProbability)) {
            EnemyType skullType =
                    (chance() <= 50) ? EnemyType::SKULL_BLUE_FLAME : EnemyType::SKULL_GREEN_FLAME;
            enemies.push_back(enemyFactory.createEnemy(nextId++, skullType, {200.0f, 200.0f}));
        }
    }
}

void DungeonLevel::spawnOrcs() {
    const auto orcIt = config.enemies.find(EnemyType::ORC);
    if (orcIt != config.enemies.end()) {
        const EnemyStatsConfig& orcStats = orcIt->second;
        if (levelNumber >= orcStats.minimum_dungeon_level &&
            rollChance(orcStats.spawn_probability)) {
            const uint16_t hordeId = hordeIds->next();
            int groupSize = 3 + (chance() % 4);  // 3 a 6 orcos
            for (int k = 0; k < groupSize; ++k) {
                Position position{static_cast<float>(100 + (k * 20)), 150.0f};
                enemies.push_back(
                        enemyFactory.createEnemy(nextId++, EnemyType::ORC, position, 0, hordeId));
            }
        }
    }
}

void DungeonLevel::spawnVampires() {
    const auto vampireMaleIt = config.enemies.find(EnemyType::VAMPIRE_MALE);
    const auto vampireFemaleIt = config.enemies.find(EnemyType::VAMPIRE_FEMALE);
    if (vampireMaleIt != config.enemies.end() && vampireFemaleIt != config.enemies.end()) {
        const EnemyStatsConfig& vampireMale = vampireMaleIt->second;
        const EnemyStatsConfig& vampireFemale = vampireFemaleIt->second;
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
    }
}

void DungeonLevel::spawnSkeletons() {
    const auto skeletonIt = config.enemies.find(EnemyType::SKELETON);
    if (skeletonIt != config.enemies.end()) {
        const EnemyStatsConfig& skeletonStats = skeletonIt->second;
        if (levelNumber >= skeletonStats.minimum_dungeon_level &&
            rollChance(skeletonStats.spawn_probability)) {
            enemies.push_back(
                    enemyFactory.createEnemy(nextId++, EnemyType::SKELETON, {150.0f, 300.0f}));
        }
    }
}

void DungeonLevel::enemySpawn() {
    spawnSkulls();
    // Orcos: Spawnean en grupos de 3 a 6
    spawnOrcs();
    // Vampiros: Spawnean en pareja (Vampiro y Vampira)
    spawnVampires();

    // Esqueletos: Spawnean solos
    spawnSkeletons();
}

bool DungeonLevel::rollChance(float probability) {
    if (probability <= 0.0F)
        return false;
    if (probability >= 1.0F)
        return true;

    std::uniform_real_distribution<float> distribution(0.0F, 1.0F);
    return distribution(rng) < probability;
}

void DungeonLevel::populateSpawns() {
    rocks.clear();
    enemies.clear();
    generateNodes();
    enemySpawn();
}

void DungeonLevel::spawnOrcHorde(const Position& center) {
    if (config.enemies.find(EnemyType::ORC) == config.enemies.end()) {
        return;
    }

    std::uniform_int_distribution<int> groupSizeDistribution(3, 6);
    const int groupSize = groupSizeDistribution(rng);
    const uint16_t hordeId = hordeIds->next();

    for (int i = 0; i < groupSize; ++i) {
        const float offsetX = static_cast<float>((i % 3) - 1) * 20.0f;
        const float offsetY = static_cast<float>(i / 3) * 20.0f;
        enemies.push_back(enemyFactory.createEnemy(
                nextId++, EnemyType::ORC, {center.x + offsetX, center.y + offsetY}, 0, hordeId));
    }
}

void DungeonLevel::updateTick(float deltaTime) {
    for (auto& enemy: enemies) {
        enemy->updateTick(deltaTime);
    }
    updateVampireFrenzy();
}

void DungeonLevel::updateVampireFrenzy() {
    for (const auto& enemy: enemies) {
        if (!isVampire(enemy->getType()) || !enemy->getIsDead()) {
            continue;
        }

        const auto* vampire = static_cast<const Vampire*>(enemy.get());
        for (auto& candidate: enemies) {
            if (candidate.get() == enemy.get() || !isVampire(candidate->getType())) {
                continue;
            }

            auto* partner = static_cast<Vampire*>(candidate.get());
            if (partner->getId() == vampire->getPartnerId() && !partner->getIsDead()) {
                partner->enterFrenzy();
            }
        }
    }
}

RockNode* DungeonLevel::findUnminedRockAt(const Position& tilePosition) {
    const auto rock =
            std::find_if(rocks.begin(), rocks.end(), [&tilePosition](const RockNode& candidate) {
                return !candidate.getIsMined() &&
                       TileGrid::sameTile(candidate.getPosition(), tilePosition);
            });
    return rock == rocks.end() ? nullptr : &(*rock);
}

void DungeonLevel::notifyBloodAt(const Position& position, float radius) {
    const float radiusSquared = radius * radius;
    for (auto& enemy: enemies) {
        if (!isVampire(enemy->getType()) || !enemy->getIsDead()) {
            continue;
        }

        const Position enemyPosition = enemy->getPosition();
        const float dx = enemyPosition.x - position.x;
        const float dy = enemyPosition.y - position.y;
        if (dx * dx + dy * dy <= radiusSquared) {
            static_cast<Vampire*>(enemy.get())->notifyBloodNearby();
        }
    }
}

MineralType DungeonLevel::getMineralType() {
    uint32_t total = 0;

    for (auto it = config.materials.cbegin(); it != config.materials.cend(); ++it) {
        const auto& material = it->second;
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

    for (auto it = config.materials.cbegin(); it != config.materials.cend(); ++it) {
        const auto& material = it->second;

        if (material.minimum_dungeon_level <= levelNumber) {
            acumulado += material.spawn_weight;

            if (roll <= acumulado) {
                return it->first;
            }
        }
    }

    throw std::runtime_error("No se encontró un mineral válido para este nivel");
}
