#include "server/model/dungeon/dungeonLevel.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <memory>
#include <random>
#include <stdexcept>
#include <utility>
#include <vector>

#include "server/constants/model/TileGrid.h"
#include "server/model/entities/enemy_factory.h"

namespace {

bool isVampire(EnemyType type) {
    return type == EnemyType::VAMPIRE_MALE || type == EnemyType::VAMPIRE_FEMALE;
}

}  // namespace

DungeonLevel::DungeonLevel(uint8_t levelNumber, const GameConfig& config,
                           std::shared_ptr<HordeIdGenerator> hordeIds,
                           std::vector<Position> spawnCells,
                           std::vector<std::pair<Position, DungeonTrapType>> wallTrapCells,
                           std::vector<Position> spikeCells):
        levelNumber(levelNumber),
        wallTrapCells(std::move(wallTrapCells)),
        spikeCells(std::move(spikeCells)),
        config(config),
        enemyFactory(config),
        rng(std::random_device{}()),
        hordeIds(std::move(hordeIds)),
        spawnCells(std::move(spawnCells)) {
    populateSpawns();
}

// Entrega una celda caminable al azar que todavia no se uso en este reparto (asi dos rocas o dos
// enemigos no caen en la misma celda). Sin celdas libres no hay donde ponerlos.
std::optional<Position> DungeonLevel::takeFreeCell() {
    if (freeCells.empty()) {
        return std::nullopt;
    }
    const Position cell = freeCells.back();
    freeCells.pop_back();
    return cell;
}

// Las `count` celdas caminables mas cercanas a `center`: sirve para que una horda aparezca junta
// pero siempre sobre piso caminable.
// Como cellsNear, pero solo entre las celdas libres del reparto actual, que además reserva: asi
// una horda o una pareja no pisan a otro enemigo, una roca o un cofre.
std::vector<Position> DungeonLevel::takeFreeCellsNear(const Position& center, std::size_t count) {
    const auto distance2 = [&center](const Position& cell) {
        const float dx = cell.x - center.x;
        const float dy = cell.y - center.y;
        return dx * dx + dy * dy;
    };
    const std::size_t amount = std::min(count, freeCells.size());
    std::partial_sort(freeCells.begin(), freeCells.begin() + static_cast<std::ptrdiff_t>(amount),
                      freeCells.end(), [&distance2](const Position& a, const Position& b) {
                          return distance2(a) < distance2(b);
                      });
    std::vector<Position> taken(freeCells.begin(),
                                freeCells.begin() + static_cast<std::ptrdiff_t>(amount));
    freeCells.erase(freeCells.begin(), freeCells.begin() + static_cast<std::ptrdiff_t>(amount));
    return taken;
}

std::vector<Position> DungeonLevel::cellsNear(const Position& center, std::size_t count) const {
    std::vector<Position> cells = spawnCells;
    const auto distance2 = [&center](const Position& cell) {
        const float dx = cell.x - center.x;
        const float dy = cell.y - center.y;
        return dx * dx + dy * dy;
    };
    const std::size_t amount = std::min(count, cells.size());
    std::partial_sort(cells.begin(), cells.begin() + static_cast<std::ptrdiff_t>(amount),
                      cells.end(), [&distance2](const Position& a, const Position& b) {
                          return distance2(a) < distance2(b);
                      });
    cells.resize(amount);
    return cells;
}

int DungeonLevel::chance() {
    std::uniform_int_distribution<int> distribution(1, 100);
    return distribution(rng);
}

void DungeonLevel::generateNodes() {
    std::uint32_t availableMaterialWeight = 0;
    for (const auto& entry: config.materials) {
        const auto& material = entry.second;
        if (material.minimum_dungeon_level <= levelNumber) {
            availableMaterialWeight += material.spawn_weight;
        }
    }

    if (availableMaterialWeight > 0) {
        const int rockCount = 6 + (levelNumber % 5);

        for (int i = 0; i < rockCount; ++i) {
            const std::optional<Position> position = takeFreeCell();
            if (!position.has_value()) {
                break;
            }

            MineralType type = getMineralType();

            rocks.emplace_back(nextId++, type, *position, config.materials.at(type));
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
            if (const auto cell = takeFreeCell()) {
                enemies.push_back(enemyFactory.createEnemy(nextId++, skullType, *cell));
            }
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
            // La horda aparece junta: en celdas caminables cercanas a una celda elegida al azar.
            const auto center = takeFreeCell();
            if (!center.has_value()) {
                return;
            }
            freeCells.push_back(*center);
            const auto nearbyCells =
                    takeFreeCellsNear(*center, static_cast<std::size_t>(groupSize));
            std::transform(nearbyCells.begin(), nearbyCells.end(), std::back_inserter(enemies),
                           [&](const Position& position) {
                               return enemyFactory.createEnemy(nextId++, EnemyType::ORC, position,
                                                               0, hordeId);
                           });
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
            // La pareja aparece junta: una celda al azar y la caminable mas cercana.
            const auto center = takeFreeCell();
            if (!center.has_value()) {
                return;
            }
            freeCells.push_back(*center);
            const std::vector<Position> pair = takeFreeCellsNear(*center, 2);
            if (pair.size() < 2) {
                return;
            }
            uint16_t maleId = nextId++;
            uint16_t femaleId = nextId++;

            enemies.push_back(
                    enemyFactory.createEnemy(maleId, EnemyType::VAMPIRE_MALE, pair[0], femaleId));
            enemies.push_back(
                    enemyFactory.createEnemy(femaleId, EnemyType::VAMPIRE_FEMALE, pair[1], maleId));
        }
    }
}

void DungeonLevel::spawnSkeletons() {
    const auto skeletonIt = config.enemies.find(EnemyType::SKELETON);
    if (skeletonIt != config.enemies.end()) {
        const EnemyStatsConfig& skeletonStats = skeletonIt->second;
        if (levelNumber >= skeletonStats.minimum_dungeon_level &&
            rollChance(skeletonStats.spawn_probability)) {
            if (const auto cell = takeFreeCell()) {
                enemies.push_back(enemyFactory.createEnemy(nextId++, EnemyType::SKELETON, *cell));
            }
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

DungeonTrapState DungeonTrap::state() const {
    if (phase < 2.5F) {
        return DungeonTrapState::INACTIVE;
    }
    return phase < 3.0F ? DungeonTrapState::WARNING : DungeonTrapState::ACTIVE;
}

void DungeonTrap::advance(float deltaTime) {
    if (deltaTime <= 0.0F) {
        return;
    }
    phase += deltaTime;
    if (phase >= 4.0F) {
        phase = std::fmod(phase, 4.0F);
        hitPlayers.clear();
    }
}

void DungeonLevel::generateHazards() {
    // Las hordas y las parejas pueden ocupar celdas que no retiraron de freeCells.
    // Excluirlas antes de repartir los nuevos objetos.
    std::erase_if(freeCells, [this](const Position& cell) {
        return std::any_of(enemies.begin(), enemies.end(),
                           [&cell](const auto& enemy) { return enemy->getPosition() == cell; });
    });
    // Los lanzallamas del mapa (puestos en el editor) están siempre; su piso no se reparte.
    for (const auto& [position, type]: wallTrapCells) {
        traps.push_back({nextId++, position, type, 0.0F, {}});
        std::erase(freeCells, position);
    }
    if (const auto cell = takeFreeCell()) {
        treasures.push_back({nextId++, *cell, 100u * levelNumber});
    }
    if (!spikeCells.empty()) {
        float phase = 0.0F;
        for (const Position& cell: spikeCells) {
            traps.push_back({nextId++, cell, DungeonTrapType::SPIKES, phase, {}});
            std::erase(freeCells, cell);
            phase = std::fmod(phase + 1.0F, 4.0F);
        }
        return;
    }
    for (int i = 0; i < 2; ++i) {
        if (const auto cell = takeFreeCell()) {
            traps.push_back({nextId++, *cell, DungeonTrapType::SPIKES, static_cast<float>(i), {}});
        }
    }
}

uint32_t DungeonLevel::claimTreasure(uint16_t id) {
    const auto it = std::find_if(treasures.begin(), treasures.end(),
                                 [id](const auto& chest) { return chest.id == id; });
    if (it == treasures.end()) {
        return 0;
    }
    return std::exchange(it->gold, 0u);
}

void DungeonLevel::forEachTrap(const std::function<void(DungeonTrap&)>& visit) {
    for (auto& trap: traps) {
        visit(trap);
    }
}

void DungeonLevel::populateSpawns() {
    rocks.clear();
    clearEnemies();
    treasures.clear();
    traps.clear();
    // Cada reparto parte de todas las celdas libres, mezcladas.
    freeCells = spawnCells;
    std::shuffle(freeCells.begin(), freeCells.end(), rng);
    generateNodes();
    enemySpawn();
    ensureEnemy();
    generateHazards();
}

void DungeonLevel::ensureEnemy() {
    if (!enemies.empty() || spawnCells.empty()) {
        return;
    }

    const auto cell = takeFreeCell();
    const Position position = cell.has_value() ? *cell : spawnCells.front();
    const auto skeleton = config.enemies.find(EnemyType::SKELETON);
    if (skeleton != config.enemies.end() && levelNumber >= skeleton->second.minimum_dungeon_level) {
        enemies.push_back(enemyFactory.createEnemy(nextId++, EnemyType::SKELETON, position));
        return;
    }
    for (const auto& [type, stats]: config.enemies) {
        if (levelNumber >= stats.minimum_dungeon_level) {
            enemies.push_back(enemyFactory.createEnemy(nextId++, type, position));
            return;
        }
    }
}

void DungeonLevel::spawnOrcHorde(const Position& center) {
    if (config.enemies.find(EnemyType::ORC) == config.enemies.end()) {
        return;
    }

    std::uniform_int_distribution<int> groupSizeDistribution(3, 6);
    const int groupSize = groupSizeDistribution(rng);
    const uint16_t hordeId = hordeIds->next();

    // La horda sale de la roca: aparece en las celdas caminables mas cercanas a ella.
    const auto nearbyCells = cellsNear(center, static_cast<std::size_t>(groupSize));
    std::transform(nearbyCells.begin(), nearbyCells.end(), std::back_inserter(enemies),
                   [&](const Position& position) {
                       return enemyFactory.createEnemy(nextId++, EnemyType::ORC, position, 0,
                                                       hordeId);
                   });
}

bool DungeonLevel::launchSkullProjectile(const Enemy& enemy, const Position& target, float range) {
    constexpr std::size_t MAX_PROJECTILES = 128;
    if (projectiles.size() >= MAX_PROJECTILES || range <= 0.0F) {
        return false;
    }
    const Position origin = enemy.getPosition();
    const float dx = target.x - origin.x;
    const float dy = target.y - origin.y;
    const float distance = std::hypot(dx, dy);
    const Position direction =
            distance > 0.001F ? Position{dx / distance, dy / distance} : Position{1.0F, 0.0F};
    projectiles.push_back(
            {nextId++, enemy.getType(), origin, direction, range, enemy.getAttackDamage()});
    return true;
}

void DungeonLevel::updateProjectiles(const std::function<bool(SkullProjectile&)>& advance) {
    for (auto it = projectiles.begin(); it != projectiles.end();) {
        if (advance(*it)) {
            it = projectiles.erase(it);
        } else {
            ++it;
        }
    }
}

void DungeonLevel::updateTick(float deltaTime) {
    for (auto& enemy: enemies) {
        enemy->updateTick(deltaTime);
    }
    updateVampireFrenzy();
}

void DungeonLevel::updateVampireFrenzy() {
    // El frenesí dura mientras la pareja siga muerta: si revive, el que quedó vivo se calma.
    for (const auto& enemy: enemies) {
        if (!isVampire(enemy->getType()) || enemy->getIsDead()) {
            continue;
        }

        auto* vampire = static_cast<Vampire*>(enemy.get());
        const auto partner = std::find_if(enemies.begin(), enemies.end(), [vampire](const auto& c) {
            return c->getId() == vampire->getPartnerId();
        });
        if (partner == enemies.end()) {
            continue;
        }
        if ((*partner)->getIsDead()) {
            vampire->enterFrenzy();
        } else {
            vampire->exitFrenzy();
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
